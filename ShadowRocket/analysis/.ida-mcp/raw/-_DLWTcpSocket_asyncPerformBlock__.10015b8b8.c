// -[DLWTcpSocket asyncPerformBlock:] @ 0x10015b8b8
void __cdecl -[DLWTcpSocket asyncPerformBlock:](DLWTcpSocket *self, SEL a2, id a3)
{
  id v4; // x20
  OS_dispatch_queue *v5; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket localSocketQueue](self, "localSocketQueue"));
  dispatch_async((dispatch_queue_t)v5, v4);
  objc_release(v4);
  objc_release(v5);
}
