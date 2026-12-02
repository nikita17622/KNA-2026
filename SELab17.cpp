#include <iostream>
#include <locale>
#include <cwchar>
#include <fstream>
#include "MFST.h" // магазинный автомат
#include "GRB.h"
#include "Error.h"
#include "Parm.h"
#include "Log.h"
#include "In.h"
#include "Lexer.h"
#include "LT.h"
#include "IT.h"
#include <tchar.h>


int wmain(int argc, wchar_t* argv[])
{
	setlocale(LC_ALL, "rus");
	Log::LOG log;
	try
	{
		Parm::PARM parm = Parm::getparm(argc, argv);   // разбор -in: -out: -log:
		log = Log::getlog(parm.log);                   // открыть протокол
		In::IN in = In::getin(parm.in);                // прочитать и очистить исходный текст

		Log::WriteLog(log);
		Log::WriteParm(log, parm);
		Log::WriteIn(log, in);

		LEXER::Lexer lexer;
		lexer.LexicalAnalysis(in, log);                // текст -> ТЛ + ТИ
		lexer.PrintTables(log);                        // ТЛ и ТИ в протокол (до ПОЛИЗ)

		// ДОБАВИТЬ 1: конец ленты '$'. Это дно стека автомата: без него лента может закончиться
		// раньше стека (пропущена '}' или ';'), и автомат ошибочно сочтёт разбор успешным.
		LT::Entry dollar;
		dollar.lexema[0] = '$';
		dollar.numberStr = lexer.lexTable.size > 0 ? lexer.lexTable.table[lexer.lexTable.size - 1].numberStr : 1;
		dollar.idxTI = LT_TI_NULLIDX;
		LT::Add(lexer.lexTable, dollar);               // обязательно ДО создания Mfst: он копирует размер ТЛ

		MFST_TRACE_START // отладка

			MFST::Mfst mfst(lexer, GRB::getGreibach());    // автомат: лента из ТЛ, в стеке '$' и стартовый символ S
		bool syntaxOk = mfst.start();                  // разбор; при успехе внутри: вывод -> дерево -> ПОЛИЗ в ТЛ
		// ДОБАВИТЬ 2 (УБРАТЬ): mfst.savededucation() здесь больше не нужен, start() делает это сам

		if (syntaxOk)
		{
			mfst.printrules();                         // последовательность применённых правил (отладка)

			// Дерево разбора - в протокол. Печатать строго ДО ПОЛИЗ: потом в ТЛ лежит уже польская запись.
			Log::WriteLine(log, "", "");
			Log::WriteLine(log, "ДЕРЕВО РАЗБОРА", "");
			mfst.printtree(mfst.root, log);

			// Каждое внешнее E переписывается польской записью прямо в ТЛ (и печатается в консоль)
			mfst.polishexpressions(mfst.root);

			// ДОБАВИТЬ 3: ТЛ после преобразования выражений в польскую запись
			Log::WriteLine(log, "", "");
			Log::WriteLine(log, "ТАБЛИЦА ЛЕКСЕМ ПОСЛЕ ПРЕОБРАЗОВАНИЯ ВЫРАЖЕНИЙ В ПОЛИЗ ('#' - заполнитель)", "");
			lexer.PrintTables(log);

			// здесь следующий этап: семантический анализ по lexer.lexTable, lexer.idTable и дереву mfst.root
		}
		else
		{
			// ДОБАВИТЬ 4: диагностика синтаксических ошибок в протокол (автомат печатает её только в консоль)
			char buf[MFST_DIAGN_MAXSIZE];
			for (short i = 0; i < MFST_DIAGN_NUMBER; i++)
			{
				char* d = mfst.getDiagnosis(i, buf);
				if (*d) Log::WriteLine(log, d, "");
			}
		}

		mfst.freetree(mfst.root);                      // ДОБАВИТЬ 5: освободить дерево разбора

		LT::Delete(lexer.lexTable);
		IT::Delete(lexer.idTable);

		Log::Close(log);
		delete[] in.text;

		std::cout << (syntaxOk ? "Лексический и синтаксический анализ выполнены."
			: "Синтаксический анализ завершён с ошибками (см. протокол).") << std::endl;
	}

	catch (Error::ERROR e)
	{
		Log::WriteError(log, e);
		Log::Close(log);
		std::cout << "Ошибка " << e.id << ": " << e.message << std::endl;
	}

	system("pause");
	return 0;
}
