// -[DLWRuleManager defaultBypassTun] @ 0x10008a784
id __cdecl -[DLWRuleManager defaultBypassTun](DLWRuleManager *self, SEL a2)
{
  _QWORD v3[3]; // [xsp+0h] [xbp-20h] BYREF

  v3[0] = CFSTR("239.255.255.250/32");
  v3[1] = CFSTR("224.0.0.251/32");
  v3[2] = CFSTR("ff02::fb/128");
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v3, 3)));
}
