// -[DLWRewriteRuleParser processUnquotedToken] @ 0x1001d410c
id __cdecl -[DLWRewriteRuleParser processUnquotedToken](DLWRewriteRuleParser *self, SEL a2)
{
  unsigned __int64 currentIndex; // x19
  unsigned __int64 v4; // x21
  unsigned __int64 v5; // x8
  NSString *v6; // x0

  currentIndex = self->_currentIndex;
  if ( currentIndex < -[NSString length](self->_string, "length") )
  {
    do
    {
      if ( -[DLWRewriteRuleParser isEndChar:](
             self,
             "isEndChar:",
             -[NSString characterAtIndex:](self->_string, "characterAtIndex:", self->_currentIndex)) )
      {
        break;
      }
      v4 = self->_currentIndex + 1;
      self->_currentIndex = v4;
    }
    while ( v4 < -[NSString length](self->_string, "length") );
  }
  v5 = self->_currentIndex;
  if ( v5 == currentIndex )
    v6 = 0;
  else
    v6 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](self->_string, "substringWithRange:", currentIndex, v5 - currentIndex));
  return objc_autoreleaseReturnValue(v6);
}
