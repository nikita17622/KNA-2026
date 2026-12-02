#include "MFST.h"
#include "GRB.h"
#include "Lexer.h"
#include "Polish.h"
#include <cstdio>
#include <cstring>
namespace MFST
{
#define ERROR_MAXSIZE_MESSAGE 200
#define MFST_DIAGN_MAXSIZE (2*ERROR_MAXSIZE_MESSAGE)
#define MFST_DIAGN_NUMBER 3

	int FST_TRACE_n = -1;
	char rbuf[205], sbuf[205], lbuf[1024]; // печать
	MfstState::MfstState()
	{
		lenta_position = 0;
		nrule = -1;
		nrulechain = -1;
	};

	MfstState::MfstState(short pposition, MFSTSTSTACK pst, short pnrulechain)
	{
		lenta_position = pposition;
		st = pst;
		nrulechain = pnrulechain;
	};

	MfstState::MfstState(short pposition, MFSTSTSTACK pst, short pnrule, short pnrulechain)
	{
		lenta_position = pposition;
		st = pst;
		nrule = pnrule;
		nrulechain = pnrulechain;
	};
	//Конструктор (для формирования диагностики)
	Mfst::MfstDiagnosis::MfstDiagnosis()
	{
		lenta_position = -1;
		rc_step = SURPRISE;
		nrule = -1;
		nrule_chain = -1;
		errid = 0;
	};

	Mfst::MfstDiagnosis::MfstDiagnosis(short plenta_position, RC_STEP prc_step, short pnrule, short pnrule_chain)
	{
		lenta_position = plenta_position;
		rc_step = prc_step;
		nrule = pnrule;
		nrule_chain = pnrule_chain;
		errid = 0;
	};

	Mfst::Mfst() { lenta = 0; lenta_size = lenta_position = 0; root = nullptr; };
	Mfst::Mfst(LEXER::Lexer plex, GRB::Greibach pgrebach)
	{
		grebach = pgrebach;
		lex = plex;
		lenta = new short[lenta_size = lex.lexTable.size];
		for (int k = 0; k < lenta_size; k++) lenta[k] = TS(lex.lexTable.table[k].lexema[0]);
		lenta_position = 0;
		root = nullptr;
		st.push(grebach.stbottomT);
		st.push(grebach.startN);
		nrulechain = -1;
	};
	//Шаг работы МП-автомата
	Mfst::RC_STEP Mfst::step()
	{
		RC_STEP rc = SURPRISE;
		if (lenta_position < lenta_size)
		{
			if (ISNS(st.top()))
			{
				GRB::Rule rule;
				if ((nrule = grebach.getRule(st.top(), rule)) >= 0)
				{
					GRB::Rule::Chain chain;
					if ((nrulechain = rule.getNextChain(lenta[lenta_position], chain, nrulechain + 1)) >= 0)
					{
						MFST_TRACE1
							savestate(); st.pop(); push_chain(chain); rc = NS_OK;
						MFST_TRACE2
					}
					else
					{
						MFST_TRACE4("TNS_NORULECHAIN/NS_NORULE")
							savediagnosis(NS_NORULECHAIN); rc = SYNTAX_ERROR;
					};
				}
				else rc = NS_ERROR;
			}
			else if ((st.top() == lenta[lenta_position]))
			{
				lenta_position++; st.pop(); nrulechain = -1; rc = TS_OK;
				MFST_TRACE3
			}
			else { MFST_TRACE4("TS_NOK") savediagnosis(TS_NOK); rc = SYNTAX_ERROR; };
		}
		else { rc = LENTA_END; MFST_TRACE4("LENTA_END") };
		return rc;
	};
	//Функция для размещения реверса цепочки правила грамматики в стек МП-avt
	bool Mfst::push_chain(GRB::Rule::Chain chain)
	{
		for (int k = chain.size - 1; k >= 0; k--) st.push(chain.nt[k]);
		return true;
	};
	//Сохранение текущего состояния МП-автомата
	bool Mfst::savestate()
	{
		storestate.push(MfstState(lenta_position, st, nrule, nrulechain));
		MFST_TRACE6("SAVESTATE:", storestate.size());
		return true;
	};
	//Сохранение диагностики работы МП-автомата
	bool Mfst::reststate()
	{
		bool rc = false;
		MfstState state;
		if (rc = (storestate.size() > 0))
		{
			state = storestate.top();
			lenta_position = state.lenta_position;
			st = state.st;
			nrule = state.nrule;
			nrulechain = state.nrulechain;
			storestate.pop();
			MFST_TRACE5("RESSTATE")
				MFST_TRACE2
		};
		return rc;
	};

	//Сохранение диагностики: первая ошибка и есть настоящая (грамматика детерминирована, откат ничего не даёт)
	bool Mfst::savediagnosis(RC_STEP prc_step)
	{
		diagnosis[0] = MfstDiagnosis(lenta_position, prc_step, nrule, nrulechain);
		diagnosis[0].errid = errorcode(prc_step);
		for (short j = 1; j < MFST_DIAGN_NUMBER; j++) diagnosis[j].lenta_position = -1;
		return true;
	};
	//Код ошибки по месту отказа.
	//  TS_NOK         - на вершине стека терминал, которого нет на ленте: код по ожидаемому терминалу;
	//  NS_NORULECHAIN - для нетерминала нет цепочки под найденную лексему: код по нетерминалу,
	//                   уточнённый тем, что нашли на ленте (напр. вместо ';' пришла следующая инструкция -> нет ';').
	short Mfst::errorcode(RC_STEP prc_step)
	{
		char top = GRB::Rule::Chain::alphabet_to_char(st.top()); // ожидаемый терминал / разбираемый нетерминал
		char found = GRB::Rule::Chain::alphabet_to_char(lenta[lenta_position]); // что на ленте
		if (prc_step == TS_NOK)
		{
			switch (top)
			{
			case ';': return 605; // пропущена ';'
			case '(': return 606; // ожидалась '('
			case ')': return 607; // ожидалась ')'
			case '{': return 608; // ожидалась '{'
			case '}': return 609; // ожидалась '}'
			case ':': return 610; // ожидалось ':'
			case 't': return 611; // ожидался тип данных
			case 'i': return 612; // ожидался идентификатор
			case '^': return 613; // ожидалась '->'
			case 'w': return 614; // ожидалось while после тела do
			}
			return 600;
		}
		switch (top)
		{
		case 'S': return 600; // программа начинается не с fn
		case 'H': return 617; // после fn нет имени
		case 'P': return 603; // параметры функции
		case 'Y': return (found == '{' || found == '^') ? 607 : 603; // не закрыта ')' списка параметров
		case 'K': case 'U': return 616; // после функции не fn и не конец программы
		case 'N': return found == '$' ? 609 : 601; // конец текста внутри блока / ошибочный оператор
		case 'X': return strchr("LipnrDw?}$", found) ? 605 : 618; // let без ';' (пошла следующая инструкция) / нет '=' или ';'
		case 'Q': return 619; // после имени нет '=' и '('
		case 'E': case 'C': return 615; // нет операнда
		case 'I': case 'M': return found == ')' ? 607 : strchr("il(", found) ? 620 : 605; // лишняя ')' / два операнда подряд / нет ';'
		case 'J': case 'O': return strchr("il(", found) ? 620 : 607; // два операнда подряд / не закрыта ')'
		case 'W': case 'A': return 604; // параметры вызова
		case 'V': case 'R': return strchr(";{}$", found) ? 607 : strchr("il(", found) ? 620 : 604;
		}
		return 600;
	};

	//Запуск МП-автомата
	bool Mfst::start()
	{
		bool rc = false;
		RC_STEP rc_step = SURPRISE;
		char buf[MFST_DIAGN_MAXSIZE];
		rc_step = step();
		while (rc_step == NS_OK || rc_step == TS_OK) rc_step = step();
		switch (rc_step)
		{
		case LENTA_END:
			MFST_TRACE4("----->LENTA_END")
				std::cout << "-------------------------------------------------------------------------------------" << std::endl;
			sprintf_s(buf, MFST_DIAGN_MAXSIZE, "%d: всего строк %d, синтаксический анализ выполнен без ошибок", 0, lenta_size);
			std::cout << std::setw(4) << std::left << 0 << ": всего строк " << lenta_size << ", синтаксический анализ выполнен без ошибок" << std::endl;
			rc = true;
			savededucation(); // вывод = стек сохранённых состояний
			buildtree(); // дерево разбора по успешной цепочке (ПОЛИЗ вызывается из main после printtree)
			break;
		case SYNTAX_ERROR:
			MFST_TRACE4("----->SYNTAX_ERROR")
				std::cout << "-------------------------------------------------------------------------------------" << std::endl;
			std::cout << getDiagnosis(0, buf) << std::endl;
			break;
		case NS_NORULE:
			MFST_TRACE4("----->NS_NORULE")
				std::cout << "-------------------------------------------------------------------------------------" << std::endl;
			std::cout << getDiagnosis(0, buf) << std::endl;
			std::cout << getDiagnosis(1, buf) << std::endl;
			std::cout << getDiagnosis(2, buf) << std::endl;
			break;
		case NS_NORULECHAIN: MFST_TRACE4("----->NS_NORULENORULECHAIN") break;
		case NS_ERROR: MFST_TRACE4("----->NS_ERROR") break;
		case SURPRISE: MFST_TRACE4("------>SURPRISE") break;
		}
		return rc;
	};
	//Функция получения содержимого стека с преобразованием
	char* Mfst::getCSt(char* buf) {
		for (int k = (signed)st.size() - 1; k >= 0; --k)
		{
			short p = st.c[k];
			buf[st.size() - 1 - k] = GRB::Rule::Chain::alphabet_to_char(p);
		}
		buf[st.size()] = 0x00;
		return buf;
	};
	//Функция подготовка буфера для вывода ленты
	char* Mfst::getCLenta(char* buf, short pos, short n)
	{
		short i, k = (pos + n < lenta_size) ? pos + n : lenta_size;
		for (i = pos; i < k; i++) buf[i - pos] = GRB::Rule::Chain::alphabet_to_char(lenta[i]);
		buf[i - pos] = 0x00;
		return buf;
	};
	//диагностического сообщения с указанием местоположения ошибки
	char* Mfst::getDiagnosis(short n, char* buf)
	{
		char* rc = (char*)"";
		int errid = 0;
		int lpos = -1;
		if (n < MFST_DIAGN_NUMBER && (lpos = diagnosis[n].lenta_position) >= 0)
		{
			errid = diagnosis[n].errid;
			Error::ERROR err = Error::geterror(errid);
			int line = lex.lexTable.table[(errid == 605 && lpos > 0) ? lpos - 1 : lpos].numberStr; // ';' пропущена в конце ПРЕДЫДУЩЕЙ лексемы
			sprintf_s(buf, MFST_DIAGN_MAXSIZE, "%d: строка %d, %s", err.id, line, err.message);
			rc = buf;
		};
		return rc;
	};
	//Вывод правила грамматики (в режиме отладки)
	void Mfst::printrules() {
		MfstState state;
		GRB::Rule rule;
		for (unsigned short k = 0; k < storestate.size(); k++)
		{
			state = storestate.c[k];
			rule = grebach.getRule(state.nrule);
			MFST_TRACE7
		};
	};
	//Сохранение диагностики
	bool Mfst::savededucation() {
		MfstState state;
		GRB::Rule rule;
		deducation.nrules = new short[deducation.size = storestate.size()];
		deducation.nrulechains = new short[deducation.size];
		for (unsigned short k = 0; k < storestate.size(); k++)
		{
			state = storestate.c[k];
			deducation.nrules[k] = state.nrule;
			deducation.nrulechains[k] = state.nrulechain;
		};
		return true;
	};

	//Поддерево для символа sym. Вывод левосторонний, поэтому обход в глубину слева направо
	//берёт правила из deducation ровно в том порядке, в котором их применял автомат.
	Node* Mfst::buildnode(GRBALPHABET sym, Node* parent, int& d, int& pos)
	{
		Node* n = new Node(sym, parent);
		n->first = pos;
		if (GRB::Rule::Chain::isT(sym)) { n->last = pos++; return n; } // терминал = ровно одна лексема
		if (d >= deducation.size) { n->last = pos - 1; return n; } // защита: вывод кончился раньше
		GRB::Rule::Chain chain = grebach.getRule(deducation.nrules[d]).chains[deducation.nrulechains[d]];
		d++;
		for (short k = 0; k < chain.size; k++) n->children.push_back(buildnode(chain.nt[k], n, d, pos));
		n->last = pos - 1; // pos уже сдвинут за последний терминал поддерева
		return n;
	};
	//Построение дерева разбора. true - использован весь вывод и покрыты все лексемы (кроме '$')
	bool Mfst::buildtree()
	{
		int d = 0, pos = 0;
		freetree(root);
		root = buildnode(grebach.startN, nullptr, d, pos);
		return d == deducation.size && pos == lenta_size - 1;
	};
	void Mfst::freetree(Node* n)
	{
		if (!n) return;
		for (Node* ch : n->children) freetree(ch);
		if (n == root) root = nullptr;
		delete n;
	};
	//Берём нетерминалы E верхнего уровня. Вложенные E (внутри E и M) лежат в диапазоне
	//внешнего, поэтому в них не заходим: PolishNotation сама разбирает всё выражение.
	void Mfst::polishexpressions(Node* n)
	{
		if (!n) return;
		if (n->symbol == NS('E')) { PolishNotation(n->first, lex.lexTable, lex.idTable); return; }
		for (Node* ch : n->children) polishexpressions(ch);
	};
	//Вывод дерева разбора в протокол: отступ = глубина. Нетерминал - <символ> и диапазон лексем,
	//терминал - буква лексемы и расшифровка (имя идентификатора, значение литерала, знак операции).
	//Вызывать ДО polishexpressions: после неё в таблице лексем лежит уже ПОЛИЗ.
	void Mfst::printtree(Node* n, Log::LOG& log, int depth)
	{
		if (!n) return;
		char buf[700], what[300];
		if (GRB::Rule::Chain::isN(n->symbol))
			sprintf_s(buf, "%*s<%c>  [лексемы %d..%d]", depth * 2, "", GRB::Rule::Chain::alphabet_to_char(n->symbol), n->first, n->last);
		else
		{
			LT::Entry& e = lex.lexTable.table[n->first];
			char c = e.lexema[0];
			EntryToString(e, lex.idTable, what, sizeof(what));
			if (what[0] == c && what[1] == '\0') sprintf_s(buf, "%*s%c  (лексема %d, строка %d)", depth * 2, "", c, n->first, e.numberStr);
			else sprintf_s(buf, "%*s%c  %s  (лексема %d, строка %d)", depth * 2, "", c, what, n->first, e.numberStr);
		}
		Log::WriteLine(log, buf, "");
		for (Node* ch : n->children) printtree(ch, log, depth + 1);
	};
}