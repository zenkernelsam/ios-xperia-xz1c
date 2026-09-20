// -[DLWRuleManager defaultSkipProxy] @ 0x10008a804
id __cdecl -[DLWRuleManager defaultSkipProxy](DLWRuleManager *self, SEL a2)
{
  _QWORD v3[6]; // [xsp+8h] [xbp-38h] BYREF

  v3[0] = CFSTR("192.168.0.0/16");
  v3[1] = CFSTR("10.0.0.0/8");
  v3[2] = CFSTR("172.16.0.0/12");
  v3[3] = CFSTR("localhost");
  v3[4] = CFSTR("*.local");
  v3[5] = CFSTR("captive.apple.com");
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v3, 6)));
}
