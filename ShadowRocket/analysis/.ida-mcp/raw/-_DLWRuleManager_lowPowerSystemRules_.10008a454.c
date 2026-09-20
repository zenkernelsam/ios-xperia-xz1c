// -[DLWRuleManager lowPowerSystemRules] @ 0x10008a454
id __cdecl -[DLWRuleManager lowPowerSystemRules](DLWRuleManager *self, SEL a2)
{
  _QWORD v3[21]; // [xsp+0h] [xbp-B0h] BYREF

  v3[0] = CFSTR("api.smoot.apple.com");
  v3[1] = CFSTR("configuration.apple.com");
  v3[2] = CFSTR("xp.apple.com");
  v3[3] = CFSTR("smp-device-content.apple.com");
  v3[4] = CFSTR("guzzoni.apple.com");
  v3[5] = CFSTR("captive.apple.com");
  v3[6] = CFSTR("*.ess.apple.com");
  v3[7] = CFSTR("gateway.icloud.com");
  v3[8] = CFSTR("gateway.icloud.com.cn");
  v3[9] = CFSTR("*.mail.icloud.com");
  v3[10] = CFSTR("*.mail.icloud.com.cn");
  v3[11] = CFSTR("bag.itunes.apple.com");
  v3[12] = CFSTR("*.itunes.apple.com");
  v3[13] = CFSTR("*.ls.apple.com");
  v3[14] = CFSTR("ocsp2.apple.com");
  v3[15] = CFSTR("time.apple.com");
  v3[16] = CFSTR("gdmf.apple.com");
  v3[17] = CFSTR("iphone-ld.apple.com");
  v3[18] = CFSTR("swallow.apple.com");
  v3[19] = CFSTR("weatherkit.apple.com");
  v3[20] = CFSTR("mesu.apple.com");
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v3, 21)));
}
