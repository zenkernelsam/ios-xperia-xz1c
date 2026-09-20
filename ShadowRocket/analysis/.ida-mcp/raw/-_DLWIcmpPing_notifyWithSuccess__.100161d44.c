// -[DLWIcmpPing notifyWithSuccess:] @ 0x100161d44
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWIcmpPing notifyWithSuccess:](DLWIcmpPing *self, SEL a2, bool a3)
{
  _BOOL8 v3; // x19
  DLWIcmpPingDelegate *v5; // x20

  v3 = a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWIcmpPing delegate](self, "delegate"));
  -[DLWIcmpPing setSuccess:](self, "setSuccess:", v3);
  self->stateIndex = 0;
  if ( -[DLWIcmpPing socket](self, "socket") >= 1 )
  {
    close(-[DLWIcmpPing socket](self, "socket"));
    -[DLWIcmpPing setSocket:](self, "setSocket:", 0xFFFFFFFFLL);
  }
  if ( v5 )
    -[DLWIcmpPingDelegate icmpPing:didFinishWithSuccess:](v5, "icmpPing:didFinishWithSuccess:", self, v3);
  objc_release(v5);
}
