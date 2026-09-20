// -[DLWRewriteRuleParser lastToken] @ 0x1001d42bc
id __cdecl -[DLWRewriteRuleParser lastToken](DLWRewriteRuleParser *self, SEL a2)
{
  unsigned __int64 currentIndex; // x20
  void *v4; // x20
  __int64 v5; // x0
  int v6; // w21
  unsigned __int64 v7; // x22
  char v8; // w25
  void *v9; // x19
  char v10; // w26
  __int64 v11; // x0
  __int64 v12; // x24
  unsigned __int64 v13; // x24
  void *v14; // x25
  unsigned __int64 v15; // x24

  -[DLWRewriteRuleParser skipWhitespaces](self, "skipWhitespaces");
  currentIndex = self->_currentIndex;
  if ( currentIndex >= -[NSString length](self->_string, "length") )
  {
    v9 = 0;
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
    v5 = -[NSString characterAtIndex:](self->_string, "characterAtIndex:", self->_currentIndex);
    v6 = v5;
    if ( (_DWORD)v5 == 34 || (_DWORD)v5 == 39 )
    {
      objc_msgSend(v4, "appendFormat:", CFSTR("%C"), v5);
      v7 = self->_currentIndex + 1;
      self->_currentIndex = v7;
      v8 = 1;
    }
    else
    {
      v6 = 0;
      v8 = 0;
      v7 = self->_currentIndex;
    }
    if ( v7 < -[NSString length](self->_string, "length") )
    {
      while ( 2 )
      {
        v10 = 0;
        while ( 1 )
        {
          v11 = -[NSString characterAtIndex:](self->_string, "characterAtIndex:", self->_currentIndex);
          v12 = v11;
          if ( (v10 & 1) != 0 )
          {
            if ( v6 != (_DWORD)v11 )
              objc_msgSend(v4, "appendString:", CFSTR("\\"));
            goto LABEL_18;
          }
          if ( (_DWORD)v11 != 92 )
            break;
          v13 = self->_currentIndex + 1;
          self->_currentIndex = v13;
          v10 = 1;
          if ( v13 >= -[NSString length](self->_string, "length") )
          {
            objc_msgSend(v4, "appendString:", CFSTR("\\"));
            goto LABEL_19;
          }
        }
        if ( ((unsigned __int8)v8 & (v6 == (_DWORD)v11)) == 1 )
        {
          v14 = (void *)(self->_currentIndex + 1);
          if ( v14 == (void *)-[NSString length](self->_string, "length") )
          {
            objc_msgSend(v4, "deleteCharactersInRange:", 0, 1);
            ++self->_currentIndex;
            break;
          }
          v8 = 0;
        }
LABEL_18:
        objc_msgSend(v4, "appendFormat:", CFSTR("%C"), v12);
        v15 = self->_currentIndex + 1;
        self->_currentIndex = v15;
        if ( v15 < -[NSString length](self->_string, "length") )
          continue;
        break;
      }
    }
LABEL_19:
    v9 = objc_msgSend(v4, "copy");
    objc_release(v4);
  }
  return objc_autoreleaseReturnValue(v9);
}
