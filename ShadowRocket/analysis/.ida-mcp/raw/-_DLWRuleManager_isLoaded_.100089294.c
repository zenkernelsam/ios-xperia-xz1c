// -[DLWRuleManager isLoaded] @ 0x100089294
bool __cdecl -[DLWRuleManager isLoaded](DLWRuleManager *self, SEL a2)
{
  FMDatabase *v2; // x0
  bool v3; // w19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager db](self, "db"));
  v3 = v2 != 0;
  objc_release(v2);
  return v3;
}
