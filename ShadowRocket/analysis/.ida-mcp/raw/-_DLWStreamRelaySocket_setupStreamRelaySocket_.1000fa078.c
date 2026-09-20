// -[DLWStreamRelaySocket setupStreamRelaySocket] @ 0x1000fa078
void __cdecl -[DLWStreamRelaySocket setupStreamRelaySocket](DLWStreamRelaySocket *self, SEL a2)
{
  void *v3; // x20
  DLWChainSocket *v4; // x20
  OS_dispatch_queue *v5; // x21
  OS_dispatch_queue *v6; // x22
  DLWChainSocket *v7; // x20

  -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  -[DLWStreamRelaySocket setPendingWrites:](self, "setPendingWrites:", v3);
  objc_release(v3);
  v4 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
  v7 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
         v4,
         "initWithDelegate:delegateQueue:socketQueue:",
         self,
         v5,
         v6);
  -[DLWStreamRelaySocket setSocket:](self, "setSocket:", v7);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
}
