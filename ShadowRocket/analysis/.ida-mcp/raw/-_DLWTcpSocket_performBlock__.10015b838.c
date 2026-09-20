// -[DLWTcpSocket performBlock:] @ 0x10015b838
void __cdecl -[DLWTcpSocket performBlock:](DLWTcpSocket *self, SEL a2, id a3)
{
  void (*v5)(void); // x21
  OS_dispatch_queue *v6; // x19
  id v7; // x20

  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    v5 = (void (*)(void))*((_QWORD *)a3 + 2);
    v6 = (OS_dispatch_queue *)objc_retain(a3);
    v5();
  }
  else
  {
    v7 = objc_retain(a3);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket localSocketQueue](self, "localSocketQueue"));
    dispatch_sync((dispatch_queue_t)v6, v7);
    objc_release(v7);
  }
  objc_release(v6);
}
