// -[DLWTailscaleSocket stopControlWatchdogTimer] @ 0x100132178
void __cdecl -[DLWTailscaleSocket stopControlWatchdogTimer](DLWTailscaleSocket *self, SEL a2)
{
  DLWDispatchTimer *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlWatchdogTimer](self, "controlWatchdogTimer"));
  -[DLWDispatchTimer startAtForever](v2, "startAtForever");
  objc_release(v2);
}
