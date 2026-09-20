// -[DLWRuleManager systemRules] @ 0x10008a398
id __cdecl -[DLWRuleManager systemRules](DLWRuleManager *self, SEL a2)
{
  _QWORD v3[9]; // [xsp+0h] [xbp-50h] BYREF

  v3[0] = CFSTR("api.smoot.apple.com");
  v3[1] = CFSTR("configuration.apple.com");
  v3[2] = CFSTR("xp.apple.com");
  v3[3] = CFSTR("smp-device-content.apple.com");
  v3[4] = CFSTR("guzzoni.apple.com");
  v3[5] = CFSTR("captive.apple.com");
  v3[6] = CFSTR("*.ess.apple.com");
  v3[7] = CFSTR("*.push.apple.com");
  v3[8] = CFSTR("*.push-apple.com.akadns.net");
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v3, 9)));
}
