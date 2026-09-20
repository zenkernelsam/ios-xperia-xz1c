// -[FMDatabase startSavePointWithName:error:] @ 0x10023a9f0
bool __cdecl -[FMDatabase startSavePointWithName:error:](FMDatabase *self, SEL a2, id a3, id *a4)
{
  void *v6; // x22
  NSString *v7; // x21

  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "stringByReplacingOccurrencesOfString:withString:", CFSTR("'"), CFSTR("''")));
  v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("savepoint '%@';"), v6));
  objc_release(v6);
  LOBYTE(a4) = -[FMDatabase executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:](
                 self,
                 "executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:",
                 v7,
                 a4,
                 0,
                 0,
                 0);
  objc_release(v7);
  return (char)a4;
}
