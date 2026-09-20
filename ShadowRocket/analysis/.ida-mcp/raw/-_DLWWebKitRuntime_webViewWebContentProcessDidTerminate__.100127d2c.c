// -[DLWWebKitRuntime webViewWebContentProcessDidTerminate:] @ 0x100127d2c
void __cdecl -[DLWWebKitRuntime webViewWebContentProcessDidTerminate:](DLWWebKitRuntime *self, SEL a2, id a3)
{
  DLWLogger *v4; // x20

  if ( byte_100804E10 == 1 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance", a3));
    -[DLWLogger log:format:](v4, "log:format:", 3, CFSTR("script webkit web content process did terminate"));
    objc_release(v4);
  }
  -[DLWWebKitRuntime hardReset](self, "hardReset");
}
