// -[DLWLogger _scheduleTimer] @ 0x100156e50
void __cdecl -[DLWLogger _scheduleTimer](DLWLogger *self, SEL a2)
{
  id v3; // x20
  void *v4; // x21
  __int64 v5; // x8
  dispatch_time_t v6; // x1

  v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v4 = objc_msgSend(v3, "integerForKey:", CFSTR("group.com.liguangming.DebugLoggingRollingFrequency"));
  objc_release(v3);
  if ( (unsigned __int64)v4 <= 1 )
    v5 = 1;
  else
    v5 = (__int64)v4;
  v6 = dispatch_time(0, 3600000000000LL * v5);
  dispatch_source_set_timer((dispatch_source_t)self->_rollingTimer, v6, 0xFFFFFFFFFFFFFFFFLL, 0x3B9ACA00u);
}
