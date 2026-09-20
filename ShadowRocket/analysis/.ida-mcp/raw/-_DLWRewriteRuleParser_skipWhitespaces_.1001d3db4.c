// -[DLWRewriteRuleParser skipWhitespaces] @ 0x1001d3db4
void __cdecl -[DLWRewriteRuleParser skipWhitespaces](DLWRewriteRuleParser *self, SEL a2)
{
  unsigned __int64 currentIndex; // x20
  unsigned int v4; // w0
  unsigned __int64 v5; // x21

  currentIndex = self->_currentIndex;
  if ( currentIndex < -[NSString length](self->_string, "length") )
  {
    do
    {
      v4 = -[NSString characterAtIndex:](self->_string, "characterAtIndex:", self->_currentIndex);
      if ( v4 > 0x7F )
      {
        if ( !__maskrune(v4, 0x4000u) )
          return;
      }
      else if ( (_DefaultRuneLocale.__runetype[v4] & 0x4000) == 0 )
      {
        return;
      }
      v5 = self->_currentIndex + 1;
      self->_currentIndex = v5;
    }
    while ( v5 < -[NSString length](self->_string, "length") );
  }
}
