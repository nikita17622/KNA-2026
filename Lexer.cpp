#include "Lexer.h"
#include "Error.h"
#include <cstring>
#include <cstdlib>
#include <string>
#include <iomanip>
#include <cstdio>
#include <cstdarg>
#include <climits>
using namespace std;
namespace LEXER
{
	IT::IDDATATYPE iddatatype = IT::IDDATATYPE::NONE;
	IT::IDTYPE idtype = IT::IDTYPE::V;
	bool islet = false;

	static int  curFunc = -1;
	static bool inHeader = false;   // мы внутри скобок заголовка функции fn имя( ... ) -> идентификаторы здесь параметры
	static char nextSym = '\0';     // ближайший непробельный символ после текущего слова (отличает вызов f( от переменной)
	static int  litCount = 0;
	static int numberSep = LT_TI_NULLIDX;
	static int lastIndex = 0;
	// Инициализация при объявлении:  let x : integer = 5 ;
	// В момент ';' хвост ТЛ (ещё без ';') выглядит как  L i : t = l  - значение литерала переносим в запись переменной.
	static void ApplyInitValue(LT::LexTable& lt, IT::IdTable& it)
	{
		int n = lt.size;
		if (n < 6) return;
		const LT::Entry* e = lt.table + n - 6;
		if (e[0].lexema[0] != LEX_LET || e[1].lexema[0] != LEX_ID || e[2].lexema[0] != LEX_COLON ||
			e[3].lexema[0] != LEX_INTEGER || e[4].lexema[0] != LEX_ASSIGN || e[5].lexema[0] != LEX_LITERAL) return;

		IT::Entry& var = it.table[e[1].idxTI];
		const IT::Entry& lit = it.table[e[5].idxTI];
		if (var.iddatatype == lit.iddatatype) var.value = lit.value;   // несовпадение типов (integer = "abc") - дело семантического анализа
	}

	Lexer::Lexer()
	{
		lexTable = LT::Create(LT_MAXSIZE);
		idTable = IT::Create(TI_MAXSIZE);
		line = 0;
	}

	void Lexer::AddLex(char lexSymbol, int line)
	{
		LT::Entry ltentry;
		ltentry.lexema[0] = lexSymbol;
		ltentry.idxTI = (numberSep != LT_TI_NULLIDX) ? numberSep : LT_TI_NULLIDX;
		numberSep = LT_TI_NULLIDX;
		ltentry.numberStr = line;
		LT::Add(lexTable, ltentry);
		islet = false;
	}

	void Lexer::AddLeteral(char lexSymbol, int line, char word[])
	{
		islet = false;
		IT::Entry itentry;
		memset(&itentry, 0, sizeof(itentry));
		itentry.iddatatype = iddatatype;
		itentry.idtype = IT::L;
		sprintf_s(itentry.id, sizeof(itentry.id), "L%d", idTable.size);   // заглавная L: с идентификаторами (строчные) не пересечётся
		itentry.idxFirstLT = lexTable.size;

		if (iddatatype == IT::STR)
		{
			strncpy_s(itentry.value.valStr.str, sizeof(itentry.value.valStr.str), word, _TRUNCATE);
			itentry.value.valStr.len = (char)strlen(itentry.value.valStr.str);
		}
		else if (iddatatype == IT::SYMBOL) itentry.value.valSymbol = word[0];
		else if (iddatatype == IT::BOOL)   itentry.value.valBool = (strlen(word) == 4);       // true / false
		else { itentry.iddatatype = IT::INT; itentry.value.valInt = (int)strtoll(word, nullptr, 10); }

		LT::Entry ltentry;
		ltentry.lexema[0] = lexSymbol;
		ltentry.numberStr = line;
		ltentry.idxTI = idTable.size;          // индекс только что создаваемой записи
		IT::Add(idTable, itentry);
		LT::Add(lexTable, ltentry);
	}

	void Lexer::AddIdentifikator(char lexSymbol, int line, char word[])
	{
		int id = IsId(idTable, word);
		islet = false;

		// вид идентификатора по контексту: после fn - функция, внутри скобок заголовка - параметр, иначе переменная
		char prev = lexTable.size > 0 ? lexTable.table[lexTable.size - 1].lexema[0] : '\0';
		IT::IDTYPE kind = (prev == LEX_FUNCTION) ? IT::F : (inHeader ? IT::P : IT::V);

		if (id == -1)                          // новый идентификатор
		{
			IT::Entry itentry;
			memset(&itentry, 0, sizeof(itentry));   // значение по умолчанию: 0 / "" / false
			itentry.iddatatype = IT::NONE;          // тип появится позже: после ':' или после '->'
			itentry.idtype = kind;
			strncpy_s(itentry.id, sizeof(itentry.id), word, _TRUNCATE);   // копирует не больше 9 символов и ставит '\0'
			itentry.idxFirstLT = lexTable.size;
			id = idTable.size;
			IT::Add(idTable, itentry);
		}
		lastIndex = id;
		if (kind == IT::F) curFunc = id;       // запоминаем функцию: её тип придёт после '->'


		LT::Entry ltentry;
		ltentry.lexema[0] = lexSymbol;
		ltentry.numberStr = line;
		ltentry.idxTI = id;                    // индекс идентификатора в ТИ - и для нового, и для уже существующего
		LT::Add(lexTable, ltentry);
	}


	void Lexer::FunctionCall(char& lexSymbol, int currentLine, char word[])
	{
		if (lexSymbol == '\0') return;
		char prev = lexTable.size > 0 ? lexTable.table[lexTable.size - 1].lexema[0] : '\0';

		if (lexSymbol == LEX_ID) AddIdentifikator(lexSymbol, currentLine, word);
		else if (lexSymbol == LEX_LITERAL) AddLeteral(lexSymbol, currentLine, word);
		else if (lexSymbol == LEX_MAIN && prev == LEX_FUNCTION) AddIdentifikator(lexSymbol, currentLine, word);
		else
		{
			if (lexSymbol == LEX_INTEGER)         // 't' - любой тип данных
			{
				int n = lexTable.size;
				// имя : тип  - идентификатор лежит в ТЛ прямо перед ':' (переменная или параметр)
				if (prev == LEX_COLON && n >= 2 && lexTable.table[n - 2].lexema[0] == LEX_ID)
					idTable.table[lexTable.table[n - 2].idxTI].iddatatype = iddatatype;
				// -> тип  - тип возвращаемого значения текущей функции
				else if (prev == LEX_ARROW && curFunc >= 0)
					idTable.table[curFunc].iddatatype = iddatatype;
			}
			else if (lexSymbol == LEX_SEMICOLON) ApplyInitValue(lexTable, idTable);
			else if (lexSymbol == LEX_LEFTHESIS)
			{
				int n = lexTable.size;
				char p2 = n >= 2 ? lexTable.table[n - 2].lexema[0] : '\0';
				inHeader = (prev == LEX_ID || prev == LEX_MAIN) && p2 == LEX_FUNCTION;
			}
			else if (lexSymbol == LEX_RIGHTHESIS) inHeader = false;
			AddLex(lexSymbol, currentLine);
		}
		lexSymbol = '\0';
		iddatatype = IT::IDDATATYPE::NONE;
		idtype = IT::IDTYPE::V;
	}

	void Lexer::CallCheckFunction(char* word, char& lexSymbol, int& len, int& c, int& lengthWord)
	{
		word[lengthWord] = '\0';
		Automats::FindFST(word, lexSymbol, idtype, iddatatype, len, c, islet, numberSep);
		lengthWord = 0;
	}

	void Lexer::LexicalAnalysis(In::IN& in, Log::LOG& log)
	{
		char word[256] = "";
		char currentSymbol, lexSymbol = '\0';
		int currentPos = 0, currentLine = 1, lengthWord = 0;
		const int STR_CAP = (int)sizeof(IT::Entry::value.valStr.str) - 1;


		auto put = [&](char ch) { if (lengthWord >= STR_CAP) throw ERROR_THROW(129); word[lengthWord++] = ch; };

		for (int i = 0; i <= in.size; i++)
		{
			currentSymbol = in.text[i];
			currentPos++;

			int k = i;                         // ближайший непробельный символ (текст оканчивается '\0')
			while (in.text[k] == ' ' || in.text[k] == '\t') k++;
			nextSym = in.text[k];

			if (currentSymbol == '\n' || currentSymbol == '\0')
			{
				CallCheckFunction(word, lexSymbol, currentLine, currentPos, lengthWord);
				FunctionCall(lexSymbol, currentLine, word);
				currentLine++;
				currentPos = 0;
			}
			else if (currentSymbol == '\t' || currentSymbol == ' ' || currentSymbol == '\r')
			{
				CallCheckFunction(word, lexSymbol, currentLine, currentPos, lengthWord);
			}
			else if (strchr("(){}+=/*,;%:?", currentSymbol))
			{
				CallCheckFunction(word, lexSymbol, currentLine, currentPos, lengthWord);
				FunctionCall(lexSymbol, currentLine, word);

				word[lengthWord++] = currentSymbol;
				CallCheckFunction(word, lexSymbol, currentLine, currentPos, lengthWord);
			}
			else if (currentSymbol == '\"')
			{
				CallCheckFunction(word, lexSymbol, currentLine, currentPos, lengthWord);
				FunctionCall(lexSymbol, currentLine, word);

				currentSymbol = in.text[++i];
				currentPos++;
				while (currentSymbol != '\"')
				{
					if (currentSymbol == '\0') throw ERROR_THROW(129);
					if (currentSymbol == '\\' && in.text[i + 1] != '\0')        // \" и \\ не закрывают строку
					{
						put(currentSymbol);
						currentSymbol = in.text[++i];
					}
					put(currentSymbol);
					currentSymbol = in.text[++i];
				}
				iddatatype = IT::IDDATATYPE::STR;
				islet = true;
				CallCheckFunction(word, lexSymbol, currentLine, currentPos, lengthWord);
			}
			else if (currentSymbol == '\'')
			{
				CallCheckFunction(word, lexSymbol, currentLine, currentPos, lengthWord);
				FunctionCall(lexSymbol, currentLine, word);

				currentSymbol = in.text[++i];
				currentPos++;
				if (currentSymbol == '\'' || currentSymbol == '\0') throw ERROR_THROW(129);
				word[lengthWord++] = currentSymbol;
				if (in.text[++i] != '\'') throw ERROR_THROW(129);

				iddatatype = IT::IDDATATYPE::SYMBOL;
				islet = true;
				CallCheckFunction(word, lexSymbol, currentLine, currentPos, lengthWord);
			}
			else if (currentSymbol == '<' || currentSymbol == '>')
			{
				CallCheckFunction(word, lexSymbol, currentLine, currentPos, lengthWord);
				FunctionCall(lexSymbol, currentLine, word);

				word[lengthWord++] = currentSymbol;
				if (in.text[i + 1] == currentSymbol) { word[lengthWord++] = currentSymbol; i++; }
				CallCheckFunction(word, lexSymbol, currentLine, currentPos, lengthWord);
			}
			else if (currentSymbol == '-')
			{
				CallCheckFunction(word, lexSymbol, currentLine, currentPos, lengthWord);
				FunctionCall(lexSymbol, currentLine, word);

				word[lengthWord++] = currentSymbol;
				if (in.text[i + 1] == '>') { word[lengthWord++] = '>'; i++; }
				CallCheckFunction(word, lexSymbol, currentLine, currentPos, lengthWord);
			}
			else
			{
				if (lengthWord >= (int)sizeof(word) - 1) throw ERROR_THROW_IN(127, currentLine, currentPos);
				word[lengthWord++] = currentSymbol;
			}
			FunctionCall(lexSymbol, currentLine, word);
		}
	}

	void Lexer::PrintTables(Log::LOG& log)
	{
		if (!log.stream) return;

		*(log.stream) << "            ТАБЛИЦА ЛЕКСЕМ (ТЛ)\n";
		int currentLine = -1;

		for (int i = 0; i < lexTable.size; i++)
		{
			LT::Entry e = lexTable.table[i];
			if (e.numberStr != currentLine) {
				if (currentLine != -1) *(log.stream) << "\n";
				currentLine = e.numberStr;
				*(log.stream) << " Строка " << setw(3) << e.numberStr << ": ";
			}
			*(log.stream) << e.lexema[0];
		}
		*(log.stream) << "\n\n";

		*(log.stream) << "                     ТАБЛИЦА ИДЕНТИФИКАТОРОВ (ТИ)\n";
		*(log.stream) << "=======================================================================================\n";
		*(log.stream) << setw(5) << left << "ID"
			<< setw(15) << left << "Имя"
			<< setw(12) << left << "Тип данных"
			<< setw(15) << left << "Тип ID"
			<< setw(10) << left << "Индекс ТЛ"
			<< "Значение" << "\n";

		for (int i = 0; i < idTable.size; i++)
		{
			IT::Entry e = idTable.table[i];

			const char* typeStr = "NONE";
			if (e.iddatatype == IT::INT)    typeStr = "INT";
			if (e.iddatatype == IT::STR)    typeStr = "STR";
			if (e.iddatatype == IT::SYMBOL) typeStr = "SYMBOL";
			if (e.iddatatype == IT::BOOL)   typeStr = "BOOL";

			const char* idtypeStr = "";
			switch (e.idtype) {
			case IT::V: idtypeStr = "Переменная"; break;
			case IT::F: idtypeStr = "Функция";    break;
			case IT::P: idtypeStr = "Параметр";   break;
			case IT::L: idtypeStr = "Литерал";    break;
			}

			*(log.stream) << setw(5) << left << i
				<< setw(15) << left << e.id
				<< setw(12) << left << typeStr
				<< setw(15) << left << idtypeStr
				<< setw(10) << left << e.idxFirstLT;


			if (e.idtype == IT::F || e.idtype == IT::P || e.iddatatype == IT::NONE) *(log.stream) << "-";
			else if (e.iddatatype == IT::INT)          *(log.stream) << e.value.valInt;
			else if (e.iddatatype == IT::STR)          *(log.stream) << "\"" << e.value.valStr.str << "\"";
			else if (e.iddatatype == IT::SYMBOL)       *(log.stream) << "'" << e.value.valSymbol << "'";
			else if (e.iddatatype == IT::BOOL)         *(log.stream) << (e.value.valBool ? "true" : "false");

			*(log.stream) << "\n";
		}
		*(log.stream) << "=======================================================================================\n\n";
	}
}