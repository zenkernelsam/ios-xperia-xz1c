// -[DLWRuleResult sameWithResult:] @ 0x1001be354
bool __cdecl -[DLWRuleResult sameWithResult:](DLWRuleResult *self, SEL a2, id a3)
{
  id v4; // x20
  DLWServer *v5; // x19
  DLWServer *v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult server](self, "server"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "server"));
  objc_release(v4);
  objc_release(v6);
  objc_release(v5);
  return v5 == v6;
}
