// -[FMDatabase doubleForQuery:] @ 0x10023bf94
double __cdecl -[FMDatabase doubleForQuery:](FMDatabase *self, SEL a2, id a3)
{
  id v3; // x19
  double v4; // d8
  double v5; // d0
  char v7; // [xsp+40h] [xbp+10h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(
         -[FMDatabase executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:](
           self,
           "executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:",
           a3,
           0,
           0,
           &v7,
           1));
  v4 = 0.0;
  if ( (unsigned int)objc_msgSend(v3, "next") )
  {
    objc_msgSend(v3, "doubleForColumnIndex:", 0);
    v4 = v5;
    objc_msgSend(v3, "close");
    objc_msgSend(v3, "setParentDB:", 0);
  }
  objc_release(v3);
  return v4;
}
