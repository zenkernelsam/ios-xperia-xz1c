// -[DLWMkcpReceivingWorker updateNecessary] @ 0x100450748
bool __cdecl -[DLWMkcpReceivingWorker updateNecessary](DLWMkcpReceivingWorker *self, SEL a2)
{
  DLWMkcpAckList *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker ackList](self, "ackList"));
  v3 = -[DLWMkcpAckList hasNumbers](v2, "hasNumbers");
  objc_release(v2);
  return v3;
}
