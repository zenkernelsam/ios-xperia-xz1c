// -[DLWWeakProxy forwardInvocation:] @ 0x1000a7804
void __cdecl -[DLWWeakProxy forwardInvocation:](DLWWeakProxy *self, SEL a2, id a3)
{
  __int64 v3; // [xsp+8h] [xbp-8h] BYREF

  v3 = 0;
  objc_msgSend(a3, "setReturnValue:", &v3);
}
