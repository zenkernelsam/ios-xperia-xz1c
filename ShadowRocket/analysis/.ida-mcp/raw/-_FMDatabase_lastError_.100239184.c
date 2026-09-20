// -[FMDatabase lastError] @ 0x100239184
id __cdecl -[FMDatabase lastError](FMDatabase *self, SEL a2)
{
  id v3; // x20
  id v4; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[FMDatabase lastErrorMessage](self, "lastErrorMessage"));
  v4 = objc_retainAutoreleasedReturnValue(-[FMDatabase errorWithMessage:](self, "errorWithMessage:", v3));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
