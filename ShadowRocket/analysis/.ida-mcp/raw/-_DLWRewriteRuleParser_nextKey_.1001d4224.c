// -[DLWRewriteRuleParser nextKey] @ 0x1001d4224
id __cdecl -[DLWRewriteRuleParser nextKey](DLWRewriteRuleParser *self, SEL a2)
{
  unsigned __int64 currentIndex; // x20
  __int64 v4; // x0
  id v5; // x0

  -[DLWRewriteRuleParser skipWhitespaces](self, "skipWhitespaces");
  currentIndex = self->_currentIndex;
  if ( currentIndex >= -[NSString length](self->_string, "length") )
    return objc_autoreleaseReturnValue(0);
  v4 = -[NSString characterAtIndex:](self->_string, "characterAtIndex:", self->_currentIndex);
  self->_foundEqal = 1;
  if ( (_DWORD)v4 == 39 || (_DWORD)v4 == 34 )
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser processQuotedTokenWithQuoteChar:](self, "processQuotedTokenWithQuoteChar:", v4));
  else
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser processUnquotedToken](self, "processUnquotedToken", v4));
  ++self->_currentIndex;
  self->_foundEqal = 0;
  return objc_autoreleaseReturnValue(v5);
}
