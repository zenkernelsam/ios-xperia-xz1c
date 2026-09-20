// -[FMDatabase boolForQuery:] @ 0x10023bf0c
bool __cdecl -[FMDatabase boolForQuery:](FMDatabase *self, SEL a2, id a3)
{
  id v3; // x19
  unsigned __int8 v4; // w20
  char v6; // [xsp+30h] [xbp+10h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(
         -[FMDatabase executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:](
           self,
           "executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:",
           a3,
           0,
           0,
           &v6,
           1));
  if ( (unsigned int)objc_msgSend(v3, "next") )
  {
    v4 = (unsigned __int8)objc_msgSend(v3, "boolForColumnIndex:", 0);
    objc_msgSend(v3, "close");
    objc_msgSend(v3, "setParentDB:", 0);
  }
  else
  {
    v4 = 0;
  }
  objc_release(v3);
  return v4;
}
