#include "Polish.h"
#include <stack>
#include <vector>
#include <iostream>
#include <cstdio>

#define POLISH_FILLER '#'
#define LEX_CALL      '@'

namespace
{
	struct Item { LT::Entry e; int argc; bool call; };

	int Prio(const LT::Entry& e)
	{
		switch (e.lexema[0])
		{
		case LEX_LEFTHESIS: return 0;
		case LEX_COMMA:     return 1;
		case LEX_LESS: case LEX_GREATER: return 2;   
		case LEX_LSHIFT: case LEX_RSHIFT: return 3;
		case LEX_PLUS:   
			if (e.idxTI == '+' || e.idxTI == '-') return 4;
			if (e.idxTI == '*' || e.idxTI == '/') return 5;
			return -1;
		case LEX_PERCENT:   return 5;  
		}
		return -1;
	}

	void FlushToParen(std::stack<Item>& st, std::vector<LT::Entry>& out)
	{
		while (!st.empty() && st.top().e.lexema[0] != LEX_LEFTHESIS) { out.push_back(st.top().e); st.pop(); }
	}
}

char* EntryToString(const LT::Entry& e, IT::IdTable& it, char* buf, int size)
{
	char c = e.lexema[0];
	bool inIT = e.idxTI >= 0 && e.idxTI < it.size;
	if (c == LEX_ID && inIT) snprintf(buf, size, "%s", it.table[e.idxTI].id);
	else if (c == LEX_LITERAL && inIT)
	{
		IT::Entry& v = it.table[e.idxTI];
		switch (v.iddatatype)
		{
		case IT::INT:    snprintf(buf, size, "%d", v.value.valInt); break;
		case IT::STR:    snprintf(buf, size, "\"%s\"", v.value.valStr.str); break;
		case IT::SYMBOL: snprintf(buf, size, "'%c'", v.value.valSymbol); break;
		case IT::BOOL:   snprintf(buf, size, "%s", v.value.valBool ? "true" : "false"); break;
		default:         snprintf(buf, size, "%c", c);
		}
	}
	else if (c == LEX_CALL) snprintf(buf, size, "@%d", e.idxTI);
	else if (c == LEX_PLUS && e.idxTI > 32 && e.idxTI < 127) snprintf(buf, size, "%c", (char)e.idxTI);
	else if (c == LEX_LSHIFT) snprintf(buf, size, "<<");
	else if (c == LEX_RSHIFT) snprintf(buf, size, ">>");
	else snprintf(buf, size, "%c", c);
	return buf;
}

bool PolishNotation(int pos, LT::LexTable& lt, IT::IdTable& it)
{
	if (pos < 0 || pos >= lt.size) return false;

	int end = pos, depth = 0;
	for (; end < lt.size; end++)
	{
		char c = lt.table[end].lexema[0];
		if (c == LEX_LEFTHESIS) depth++;
		else if (c == LEX_RIGHTHESIS && depth-- == 0) break;
		else if (c == LEX_SEMICOLON) break;
	}
	int len = end - pos;
	if (len <= 0) return false;

	std::stack<Item> st;
	std::vector<LT::Entry> out;

	for (int i = pos; i < end; i++)
	{
		LT::Entry entry = lt.table[i];
		char symbol = entry.lexema[0];

		if (symbol == LEX_ID && i + 1 < end && lt.table[i + 1].lexema[0] == LEX_LEFTHESIS)
			st.push({ entry, 0, false });        
		else if (symbol == LEX_ID || symbol == LEX_LITERAL)
			out.push_back(entry);        
		else if (symbol == LEX_LEFTHESIS)
		{
			bool call = i > pos && lt.table[i - 1].lexema[0] == LEX_ID;
			st.push({ entry, (i + 1 < end && lt.table[i + 1].lexema[0] != LEX_RIGHTHESIS) ? 1 : 0, call });
		}
		else if (symbol == LEX_COMMA) 
		{
			FlushToParen(st, out);
			if (st.empty() || !st.top().call) return false;
			st.top().argc++;
		}
		else if (symbol == LEX_RIGHTHESIS)  
		{
			FlushToParen(st, out);
			if (st.empty()) return false;
			Item open = st.top(); st.pop();
			if (open.call)      
			{
				if (st.empty() || st.top().e.lexema[0] != LEX_ID) return false;
				out.push_back(st.top().e); st.pop();
				LT::Entry at = entry; at.lexema[0] = LEX_CALL; at.idxTI = open.argc;
				out.push_back(at);
			}
		}
		else if (Prio(entry) > 1)   
		{
			while (!st.empty() && st.top().e.lexema[0] != LEX_LEFTHESIS && Prio(st.top().e) >= Prio(entry))
			{
				out.push_back(st.top().e); st.pop();
			}
			st.push({ entry, 0, false });
		}
		else return false;
	}
	FlushToParen(st, out);
	if (!st.empty() || (int)out.size() > len) return false;

	for (int k = 0; k < len; k++)
	{
		if (k < (int)out.size()) lt.table[pos + k] = out[k];
		else { lt.table[pos + k].lexema[0] = POLISH_FILLER; lt.table[pos + k].idxTI = (int)LT_TI_NULLIDX; }
	}

	char buf[300];
	std::cout << pos << ": ";
	for (const LT::Entry& e : out) std::cout << EntryToString(e, it, buf, sizeof(buf)) << ' ';
	std::cout << std::endl;
	return true;
}