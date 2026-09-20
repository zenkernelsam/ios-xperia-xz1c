// -[DLWRuleManager queryWithName:block:] @ 0x1000892c8
void __cdecl -[DLWRuleManager queryWithName:block:](DLWRuleManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  void (__fastcall **v7)(id, FMDatabase *); // x20
  FMDatabase *v8; // x21

  v6 = objc_retain(a3);
  v7 = (void (__fastcall **)(id, FMDatabase *))objc_retain(a4);
  if ( !-[DLWRuleManager isLoaded](self, "isLoaded") )
    -[DLWRuleManager loadWithFileName:](self, "loadWithFileName:", v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager db](self, "db"));
  v7[2](v7, v8);
  objc_release(v7);
  objc_release(v8);
  objc_release(v6);
}
