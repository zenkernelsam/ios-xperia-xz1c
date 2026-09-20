// -[DLWRuleManager newRuleResult] @ 0x10008fa98
id __cdecl -[DLWRuleManager newRuleResult](DLWRuleManager *self, SEL a2)
{
  void *v3; // x20

  v3 = (void *)objc_opt_new(&OBJC_CLASS___DLWRuleResult, a2);
  objc_msgSend(v3, "setSourceManager:", self);
  return v3;
}
