// -[FMDatabase executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:] @ 0x10023a40c
bool __cdecl -[FMDatabase executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:](
        FMDatabase *self,
        SEL a2,
        id a3,
        id *a4,
        id a5,
        id a6,
        char *a7)
{
  id v9; // x0
  void *v10; // x19
  bool v11; // w21
  id v12; // x0

  v9 = objc_retainAutoreleasedReturnValue(
         -[FMDatabase executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:](
           self,
           "executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:",
           a3,
           a5,
           a6,
           a7,
           1));
  v10 = v9;
  if ( v9 )
  {
    v11 = (unsigned int)objc_msgSend(v9, "internalStepWithError:", a4) == 101;
  }
  else if ( a4 )
  {
    v12 = objc_autorelease(objc_retainAutoreleasedReturnValue(-[FMDatabase lastError](self, "lastError")));
    v11 = 0;
    *a4 = v12;
  }
  else
  {
    v11 = 0;
  }
  objc_release(v10);
  return v11;
}
