// -[DLWTailscaleSocket lwipContext] @ 0x100136524
id __cdecl -[DLWTailscaleSocket lwipContext](DLWTailscaleSocket *self, SEL a2)
{
  DLWLwipContext *v2; // x19
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWTailscaleSocket;
  v2 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket lwipContext](&v4, "lwipContext"));
  -[DLWLwipContext setTcpFlowTrackingEnabled:](v2, "setTcpFlowTrackingEnabled:", 1);
  return objc_autoreleaseReturnValue(v2);
}
