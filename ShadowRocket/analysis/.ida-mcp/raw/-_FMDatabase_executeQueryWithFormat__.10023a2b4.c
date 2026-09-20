// -[FMDatabase executeQueryWithFormat:] @ 0x10023a2b4
id __cdecl -[FMDatabase executeQueryWithFormat:](FMDatabase *self, SEL a2, id a3)
{
  id v4; // x21
  NSMutableString *v5; // x20
  void *v6; // x22
  id v7; // x19
  char v9; // [xsp+40h] [xbp+10h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSMutableString stringWithCapacity:](
           &OBJC_CLASS___NSMutableString,
           "stringWithCapacity:",
           objc_msgSend(v4, "length")));
  v6 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  -[FMDatabase extractSQL:argumentsList:intoString:arguments:](
    self,
    "extractSQL:argumentsList:intoString:arguments:",
    v4,
    &v9,
    v5,
    v6);
  objc_release(v4);
  v7 = objc_retainAutoreleasedReturnValue(-[FMDatabase executeQuery:withArgumentsInArray:](self, "executeQuery:withArgumentsInArray:", v5, v6));
  objc_release(v6);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v7);
}
