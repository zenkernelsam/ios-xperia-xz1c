// -[DLWHTTP3Session updateAdjustTimer] @ 0x100056b90 size=0x80
void __cdecl -[DLWHTTP3Session updateAdjustTimer](DLWHTTP3Session *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  unsigned int flags; // w20
  DLWDispatchTimer *v5; // x0
  DLWDispatchTimer *v6; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session adjustTimer](self, "adjustTimer"));
  objc_release(v3);
  if ( v3 )
  {
    flags = self->flags;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session adjustTimer](self, "adjustTimer"));
    v6 = v5;
    if ( (flags & 0x20) != 0 )
      -[DLWDispatchTimer startAfter:](v5, "startAfter:", 2000000000);
    else
      -[DLWDispatchTimer startAt:](v5, "startAt:", -1);
    objc_release(v6);
  }
}