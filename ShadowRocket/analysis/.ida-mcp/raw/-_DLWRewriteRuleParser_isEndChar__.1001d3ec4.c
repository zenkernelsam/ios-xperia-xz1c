// -[DLWRewriteRuleParser isEndChar:] @ 0x1001d3ec4
bool __cdecl -[DLWRewriteRuleParser isEndChar:](DLWRewriteRuleParser *self, SEL a2, unsigned __int16 a3)
{
  __uint32_t v4; // w0

  if ( self->_foundEqal )
    return a3 == 61;
  if ( a3 > 0x7Fu )
    v4 = __maskrune(a3, 0x4000u);
  else
    v4 = _DefaultRuneLocale.__runetype[a3] & 0x4000;
  return v4 != 0;
}
