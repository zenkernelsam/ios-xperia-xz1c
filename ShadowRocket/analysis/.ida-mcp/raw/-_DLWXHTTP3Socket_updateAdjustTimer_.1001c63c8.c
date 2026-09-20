// -[DLWXHTTP3Socket updateAdjustTimer] @ 0x1001c63c8
void __cdecl -[DLWXHTTP3Socket updateAdjustTimer](DLWXHTTP3Socket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  unsigned int flags; // w20
  DLWDispatchTimer *v5; // x0
  const char *v6; // x1
  void *v7; // x8
  DLWDispatchTimer *v8; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket adjustTimer](self, "adjustTimer"));
  objc_release(v3);
  if ( v3 )
  {
    flags = self->flags;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket adjustTimer](self, "adjustTimer"));
    v8 = v5;
    if ( (flags & 0x20) != 0 )
      objc_msgSend_startAfter_(v7, v5, v6, 2000000000);
    else
      -[DLWDispatchTimer startAt:](v5, "startAt:", -1);
    objc_release(v8);
  }
}
