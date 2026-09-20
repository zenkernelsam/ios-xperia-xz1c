// -[DLWRewriteRuleParser processEscapeCharacterInToken:] @ 0x1001d3e44
void __cdecl -[DLWRewriteRuleParser processEscapeCharacterInToken:](DLWRewriteRuleParser *self, SEL a2, id a3)
{
  id v4; // x20
  unsigned __int64 currentIndex; // x21

  v4 = objc_retain(a3);
  currentIndex = self->_currentIndex;
  if ( currentIndex < -[NSString length](self->_string, "length") )
  {
    objc_msgSend(
      v4,
      "appendFormat:",
      CFSTR("%C"),
      -[NSString characterAtIndex:](self->_string, "characterAtIndex:", self->_currentIndex++));
    self->_isEscaped = 0;
  }
  objc_release(v4);
}
