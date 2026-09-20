// -[DLWTailscaleSocket stopRegisterFollowupTimer] @ 0x1001325e0
void __cdecl -[DLWTailscaleSocket stopRegisterFollowupTimer](DLWTailscaleSocket *self, SEL a2)
{
  DLWDispatchTimer *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket registerFollowupTimer](self, "registerFollowupTimer"));
  -[DLWDispatchTimer startAtForever](v2, "startAtForever");
  objc_release(v2);
}
