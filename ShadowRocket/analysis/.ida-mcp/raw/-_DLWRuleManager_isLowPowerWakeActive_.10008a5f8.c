// -[DLWRuleManager isLowPowerWakeActive] @ 0x10008a5f8
bool __cdecl -[DLWRuleManager isLowPowerWakeActive](DLWRuleManager *self, SEL a2)
{
  id v2; // x19
  void *v3; // x20
  double Current; // d8
  double v5; // d0
  bool v6; // w21

  v2 = objc_retainAutoreleasedReturnValue((id)sub_100086B80(self, a2));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "currentManager"));
  if ( (unsigned int)objc_msgSend(v3, "lowPowerMode") )
  {
    Current = CFAbsoluteTimeGetCurrent();
    objc_msgSend(v2, "lowPowerWakeActiveUntil");
    v6 = Current <= v5;
  }
  else
  {
    v6 = 0;
  }
  objc_release(v3);
  objc_release(v2);
  return v6;
}
