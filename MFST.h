#pragma once
#include <stack>
#include <vector>
#include <iomanip>
#include "Error.h"
#include "Lexer.h"
#include "GRB.h"



#define MFST_DIAGN_MAXSIZE 2*ERROR_MAXSIZE_MESSAGE
#define MFST_DIAGN_NUMBER 3
class MFSTSTSTACK : public std::stack<short> { // стек автомата
public:
	using std::stack<short>::c;
};
namespace MFST
{

#define MFST_TRACE_START std::cout<<std::setw(4)<<std::left<<"Шаг"<<":" \
                                  <<std::setw(20)<<std::left<<" Правило" \
                                  <<std::setw(30)<<std::left<<" Входная лента" \
                                  <<std::setw(20)<<std::left<<" Стек" \
                                  <<std::endl;



#define NS(n) GRB::Rule::Chain::N(n)
#define TS(n) GRB::Rule::Chain::T(n)
#define ISNS(n) GRB::Rule::Chain::isN(n)

#define MFST_TRACE1 std::cout<<std::setw(4)<<std::left<<++FST_TRACE_n<<": " \
 <<std::setw(20)<<std::left<<rule.getCRule(rbuf, nrulechain) \
 <<std::setw(30)<<std::left<<getCLenta(lbuf, lenta_position) \
 <<std::setw(20)<<std::left<<getCSt(sbuf) \
 <<std::endl;

#define MFST_TRACE2 std::cout<<std::setw(4)<<std::left<<FST_TRACE_n<<": " \
 <<std::setw(20)<<std::left<<" " \
 <<std::setw(30)<<std::left<<getCLenta(lbuf, lenta_position) \
 <<std::setw(20)<<std::left<<getCSt(sbuf) \
 <<std::endl;

#define MFST_TRACE3 std::cout<<std::setw(4)<<std::left<<++FST_TRACE_n<<": " \
 <<std::setw(20)<<std::left<<" " \
 <<std::setw(30)<<std::left<<getCLenta(lbuf, lenta_position) \
 <<std::setw(20)<<std::left<<getCSt(sbuf) \
 <<std::endl;

#define MFST_TRACE4(c) std::cout<<std::setw(4)<<std::left<<++FST_TRACE_n<<": "<<std::setw(20)<<std::left<<c<<std::endl;
#define MFST_TRACE5(c) std::cout<<std::setw(4)<<std::left<<FST_TRACE_n<<": "<<std::setw(20)<<std::left<<c<<std::endl;
#define MFST_TRACE6(c,k) std::cout<<std::setw(4)<<std::left<<FST_TRACE_n<<": "<<std::setw(20)<<std::left<<c<<k<<std::endl;
#define MFST_TRACE7 std::cout<<std::setw(4)<<std::left<<state.lenta_position<<": " \
 <<std::setw(20)<<std::left<<rule.getCRule(rbuf, state.nrulechain) \
 <<std::endl;

	struct MfstState // состояние автомата (для сохранения)
	{
		short lenta_position; // позиция на ленте
		short nrule; // номер текущего правила
		short nrulechain; // номер текущей цепочки, текущего правила
		MFSTSTSTACK st; // стек автомата
		MfstState();
		MfstState(
			short pposition, // позиция на ленте
			MFSTSTSTACK pst, // стек автомата
			short pnrulechain // номер текущей цепочки, текущего правила
		);
		MfstState(
			short pposition, // позиция на ленте
			MFSTSTSTACK pst, // стек автомата
			short pnrule, // номер текущего правила
			short pnrulechain // номер текущей цепочки, текущего правила
		);
	};
	class MFSTSTATE : public std::stack<MfstState> { // стек автомата
	public:
		using std::stack<MfstState>::c;
	};
	struct Node // узел дерева разбора
	{
		GRBALPHABET symbol; // терминал (>0) или нетерминал (<0)
		short first; // позиция первой лексемы поддерева в таблице лексем
		short last; // позиция последней лексемы поддерева (включительно)
		Node* parent;
		std::vector<Node*> children; // потомки слева направо (для терминала пусто)
		Node(GRBALPHABET s, Node* p) : symbol(s), first(0), last(-1), parent(p) {}
	};
	struct Mfst // магазинный автомат
	{
		enum RC_STEP { // код возврата функции step
			NS_OK, // найдено правило и цепочка, цепочка записана в стек
			NS_NORULE, // не найдено правило грамматики (ошибка в грамматике)
			NS_NORULECHAIN, // не найдена походящая цепочка правила (ошибка в исходном коде)
			NS_ERROR, // неизвестный нетерминальный символ грамматики
			TS_OK, // тек. символ ленты == вершине стека, продвинулась лента, pop стека
			TS_NOK, // тек. символ ленты != вершине стека, восстановлено состояние
			LENTA_END, // текущая позиция ленты >= lenta_size
			SYNTAX_ERROR, // первая ошибка в исходном коде: разбор остановлен, диагноз сохранён
			SURPRISE // неожиданный код возврата (ошибка в step)
		};
		struct MfstDiagnosis // диагностика
		{
			short lenta_position; // позиция на ленте
			RC_STEP rc_step; // код завершения шага
			short nrule; // номер правила
			short nrule_chain; // номер цепочки правила
			short errid; // код ошибки из таблицы Error (600...)
			MfstDiagnosis();
			MfstDiagnosis(
				short plenta_position, // позиция на ленте
				RC_STEP prc_step, // код завершения шага
				short pnrule, // номер правила
				short pnrule_chain // номер цепочки правила
			);
		} diagnosis[MFST_DIAGN_NUMBER]; // последние самые глубокие сообщения

		GRBALPHABET* lenta; // перекодированная (TS/NS) лента (из LEX)
		short lenta_position; // текущая позиция на ленте
		short nrule; // номер текущего правила
		short nrulechain; // номер текущей цепочки, текущего правила
		short lenta_size; // размер ленты
		GRB::Greibach grebach; // грамматика Грейбах
		LEXER::Lexer lex; // результат работы лексического анализатора
		MFSTSTSTACK st; // стек автомата
		MFSTSTATE storestate; // стек для сохранения состояний
		Mfst();
		Mfst(
			LEXER::Lexer plex, // результат работы лексического анализатора
			GRB::Greibach pgrebach // грамматика Грейбах
		);
		char* getCSt(char* buf); // получить содержимое стека
		char* getCLenta(char* buf, short pos, short n = 25); // лента: n символов с pos
		char* getDiagnosis(short n, char* buf); // получить n-ую строку диагностики или 0x00
		bool savestate(); // сохранить состояние автомата
		bool reststate(); // восстановить состояние автомата
		bool push_chain(
			GRB::Rule::Chain chain // цепочка правила
		);
		RC_STEP step(); // выполнить шаг автомата
		bool start(); // запустить автомат
		short errorcode(RC_STEP prc_step); // код ошибки по месту отказа
		bool savediagnosis(
			RC_STEP pprc_step // код завершения шага
		);
		void printrules(); // вывести последовательность правил

		struct Deducation // вывод
		{
			short size; // количество шагов в выводе
			short* nrules; // номера правил грамматики
			short* nrulechains; // номера цепочек правил грамматики (nrules)
			Deducation() { size = 0; nrules = 0; nrulechains = 0; };
		} deducation;
		bool savededucation(); // сохранить дерево вывода

		Node* root; // корень дерева разбора (строится в start() после успешного разбора)
		Node* buildnode(GRBALPHABET sym, Node* parent, int& d, int& pos); // поддерево для символа sym
		bool buildtree(); // построить дерево по сохранённому выводу
		void freetree(Node* n); // освободить дерево
		void polishexpressions(Node* n); // каждое E верхнего уровня -> ПОЛИЗ в таблице лексем
		void printtree(Node* n, Log::LOG& log, int depth = 0); // вывести дерево разбора в протокол
	};
};