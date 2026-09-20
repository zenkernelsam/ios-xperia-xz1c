// -[DLWRewriteRuleParser processQuotedTokenWithQuoteChar:] @ 0x1001d3f20
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWRewriteRuleParser processQuotedTokenWithQuoteChar:](
        DLWRewriteRuleParser *self,
        SEL a2,
        unsigned __int16 a3)
{
  __int64 v3; // x21
  void *v5; // x19
  unsigned __int64 v6; // x22
  char v7; // w26
  __int64 v8; // x0
  __int64 v9; // x24
  unsigned __int64 v10; // x27
  unsigned __int64 currentIndex; // x24
  id v12; // x0
  void *v13; // x20

  v3 = a3;
  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
  objc_msgSend(v5, "appendFormat:", CFSTR("%C"), v3);
  v6 = self->_currentIndex + 1;
  self->_currentIndex = v6;
  if ( v6 >= -[NSString length](self->_string, "length") )
  {
LABEL_16:
    if ( self->_isEscaped )
    {
      self->_isEscaped = 0;
      objc_msgSend(v5, "appendString:", CFSTR("\\"));
    }
    goto LABEL_18;
  }
  v7 = 0;
  while ( 1 )
  {
    v8 = -[NSString characterAtIndex:](self->_string, "characterAtIndex:", self->_currentIndex);
    v9 = v8;
    if ( self->_isEscaped )
    {
      if ( (_DWORD)v8 == (_DWORD)v3 )
      {
        -[DLWRewriteRuleParser processEscapeCharacterInToken:](self, "processEscapeCharacterInToken:", v5);
        goto LABEL_15;
      }
      self->_isEscaped = 0;
      objc_msgSend(v5, "appendString:", CFSTR("\\"));
    }
    if ( (_DWORD)v9 == 92 )
    {
      self->_isEscaped = 1;
      ++self->_currentIndex;
      goto LABEL_15;
    }
    if ( (v7 & 1) != 0 && -[DLWRewriteRuleParser isEndChar:](self, "isEndChar:", v9) )
      break;
    objc_msgSend(v5, "appendFormat:", CFSTR("%C"), v9);
    v10 = self->_currentIndex + 1;
    self->_currentIndex = v10;
    if ( (_DWORD)v9 == (_DWORD)v3 )
    {
      if ( v10 >= -[NSString length](self->_string, "length")
        || -[DLWRewriteRuleParser isEndChar:](
             self,
             "isEndChar:",
             -[NSString characterAtIndex:](self->_string, "characterAtIndex:", self->_currentIndex)) )
      {
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "substringWithRange:", 1, (char *)objc_msgSend(v5, "length") - 2));
        goto LABEL_19;
      }
      v7 = 1;
    }
LABEL_15:
    currentIndex = self->_currentIndex;
    if ( currentIndex >= -[NSString length](self->_string, "length") )
      goto LABEL_16;
  }
  ++self->_currentIndex;
LABEL_18:
  v12 = objc_retain(v5);
LABEL_19:
  v13 = v12;
  objc_release(v5);
  return objc_autoreleaseReturnValue(v13);
}
