G    ::= {FUNC_DECL}*$
ASS  ::= VAR[=]EXPR
EXPR ::= TERM{[+-]TERM}*
TERM ::= P{[*/]P}*
P    ::= (EXPR)|NUM|VAR|FUNC_CALL
IF   ::= 'if'(EXPR) OP | BLOCK
OP   ::= IF|(VAR_DECL|ASS|RET|IN|OUT|FUNC_CALL';')
BLOCK ::= '{'{OP}+'}'
NUM  ::= ['+''-']NUMBER
VAR  ::= NAME
VAR_DECL ::= 'whynot' VAR [=] EXPR
NUMBER ::= ['0'-'9']+
NAME ::= ['a-z''A'-'Z']['a-z''A'-'Z''0'-'9''_']*
RET ::= 'return' EXPR 
FUNC_DECL ::= 'func' NAME '('{V,}*')' '{'{OP}* RET;'}'
FUNC_CALL ::= NAME '('{E,}*')'
IN ::= 'in' VAR
OUT ::= 'out' EXPR