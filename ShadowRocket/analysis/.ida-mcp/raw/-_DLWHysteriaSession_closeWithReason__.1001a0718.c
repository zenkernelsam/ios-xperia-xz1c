// -[DLWHysteriaSession closeWithReason:] @ 0x1001a0718 size=0x78
void __cdecl -[DLWHysteriaSession closeWithReason:](DLWHysteriaSession *self, SEL a2, id a3)
{
  id v4; // x20
  DLWMuxSessionDelegate *v5; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  objc_release(v5);
  if ( v5 )
    -[DLWHysteriaSession notifyCloseWithReason:](self, "notifyCloseWithReason:", v4);
  self->flags |= 0x100000u;
  -[DLWHysteriaSession cleanup](self, "cleanup");
  objc_release(v4);
}