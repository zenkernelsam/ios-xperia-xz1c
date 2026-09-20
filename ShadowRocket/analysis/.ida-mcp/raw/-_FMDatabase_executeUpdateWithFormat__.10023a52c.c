// -[FMDatabase executeUpdateWithFormat:] @ 0x10023a52c
bool __cdecl -[FMDatabase executeUpdateWithFormat:](FMDatabase *self, SEL a2, id a3)
{
  id v4; // x21
  NSMutableString *v5; // x20
  void *v6; // x22
  char v8; // [xsp+40h] [xbp+10h] BYREF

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
    &v8,
    v5,
    v6);
  objc_release(v4);
  LOBYTE(self) = -[FMDatabase executeUpdate:withArgumentsInArray:](self, "executeUpdate:withArgumentsInArray:", v5, v6);
  objc_release(v6);
  objc_release(v5);
  return (char)self;
}
