// -[FMDatabase tableExists:] @ 0x10023c138
bool __cdecl -[FMDatabase tableExists:](FMDatabase *self, SEL a2, id a3)
{
  void *v4; // x20
  id v5; // x19
  unsigned __int8 v6; // w21

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "lowercaseString"));
  v5 = objc_retainAutoreleasedReturnValue(
         -[FMDatabase executeQuery:](
           self,
           "executeQuery:",
           CFSTR("select [sql] from sqlite_master where [type] = 'table' and lower(name) = ?"),
           v4));
  v6 = (unsigned __int8)objc_msgSend(v5, "next");
  objc_msgSend(v5, "close");
  objc_release(v5);
  objc_release(v4);
  return v6;
}
