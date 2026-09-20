// -[DLWRuleManager markLowPowerWake] @ 0x10008a588
void __cdecl -[DLWRuleManager markLowPowerWake](DLWRuleManager *self, SEL a2)
{
  id v2; // x19
  void *v3; // x20
  unsigned int v4; // w21

  v2 = objc_retainAutoreleasedReturnValue((id)sub_100086B80(self, a2));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "currentManager"));
  v4 = (unsigned int)objc_msgSend(v3, "lowPowerMode");
  objc_release(v3);
  if ( v4 )
    objc_msgSend(v2, "setLowPowerWakeActiveUntil:", CFAbsoluteTimeGetCurrent() + 60.0);
  objc_release(v2);
}
