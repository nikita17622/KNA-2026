#pragma once
#include "LT.h"
#include "IT.h"

// Строит польскую запись (ПОЛИЗ) выражения, начинающегося в таблице лексем с позиции lextable_pos,
// и записывает её на то же место. Свободные ячейки заполняются символом-заполнителем.
// true - ПОЛИЗ построена (и выведена в консоль), false - нет (таблица лексем не изменяется).
bool PolishNotation(int lextable_pos, LT::LexTable& lextable, IT::IdTable& idtable);

// Текст лексемы для вывода: идентификатор - имя, литерал - значение, 'v' - знак операции,
// '@' - @число_аргументов, остальные - сама буква лексемы. Возвращает buf.
char* EntryToString(const LT::Entry& entry, IT::IdTable& idtable, char* buf, int size);