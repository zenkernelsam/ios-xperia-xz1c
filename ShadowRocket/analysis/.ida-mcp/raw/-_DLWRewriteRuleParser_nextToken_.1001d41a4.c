// -[DLWRewriteRuleParser nextToken] @ 0x1001d41a4
id __cdecl -[DLWRewriteRuleParser nextToken](DLWRewriteRuleParser *self, SEL a2)
{
  unsigned __int64 currentIndex; // x20
  __int64 v4; // x0
  id v6; // x0

  -[DLWRewriteRuleParser skipWhitespaces](self, "skipWhitespaces");
  currentIndex = self->_currentIndex;
  if ( currentIndex >= -[NSString length](self->_string, "length") )
    return objc_autoreleaseReturnValue(0);
  v4 = -[NSString characterAtIndex:](self->_string, "characterAtIndex:", self->_currentIndex);
  if ( (_DWORD)v4 == 39 || (_DWORD)v4 == 34 )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser processQuotedTokenWithQuoteChar:](self, "processQuotedTokenWithQuoteChar:", v4)));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser processUnquotedToken](self, "processUnquotedToken", v4));
  return objc_autoreleaseReturnValue(v6);
}
