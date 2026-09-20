// -[FMDatabase stringForQuery:] @ 0x10023bd74
id __cdecl -[FMDatabase stringForQuery:](FMDatabase *self, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x20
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
  v4 = 0;
  if ( (unsigned int)objc_msgSend(v3, "next") )
  {
    v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringForColumnIndex:", 0));
    objc_msgSend(v3, "close");
    objc_msgSend(v3, "setParentDB:", 0);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
