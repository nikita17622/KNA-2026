#pragma once
#define LEXEMA_FIXSIZE      1
#define LT_MAXSIZE          4096  
#define LT_TI_NULLIDX       0xffffffff 

#define LEX_INTEGER         't'   
#define LEX_STRING          't'
#define LEX_BOOL            't'   
#define LEX_SYMBOL          't'   
#define LEX_LET             'L'   
#define LEX_INPUT           'n'  
#define LEX_DO              'D'   
#define LEX_WHILE           'w'   
#define LEX_TRUE            'T'   
#define LEX_FALSE           'F' 
#define LEX_ID              'i'   
#define LEX_LITERAL         'l'  
#define LEX_FUNCTION        'f'
#define LEX_DECLARE         'd'
#define LEX_RETURN          'r'
#define LEX_PRINT           'p'
#define LEX_MAIN            'm'
#define LEX_SEMICOLON       ';'
#define LEX_COMMA           ','
#define LEX_LEFTBRACE       '{'
#define LEX_BRACELET        '}'
#define LEX_LEFTHESIS       '('
#define LEX_RIGHTHESIS      ')'
#define LEX_PERCENT         '%'   
#define LEX_LSHIFT          '['  
#define LEX_RSHIFT          ']'  
#define LEX_ARROW           '^'  
#define LEX_QUESTION        '?'   
#define LEX_COLON           ':'   
#define LEX_GREATER         '>'
#define LEX_LESS            '<'   
#define LEX_PLUS            'v'
#define LEX_MINUS           'v'
#define LEX_STAR            'v'
#define LEX_DIRSLASH        'v'
#define LEX_ASSIGN          '='  

namespace LT
{
    struct Entry
    {
        char lexema[LEXEMA_FIXSIZE]{};
        int numberStr;
        int idxTI;
    };
    struct LexTable
    {
        int maxsize;
        int size;
        Entry* table;
    };

    LexTable Create(int size);
    void     Add(LexTable& lextable, Entry entry);
    Entry    GetEntry(LexTable& lextable, int number);
    void     Delete(LexTable& lextable);
}