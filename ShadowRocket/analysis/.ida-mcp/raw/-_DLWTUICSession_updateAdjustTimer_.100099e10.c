// -[DLWTUICSession updateAdjustTimer] @ 0x100099e10 size=0xa4
void __cdecl -[DLWTUICSession updateAdjustTimer](DLWTUICSession *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  unsigned int flags; // w20
  DLWDispatchTimer *v5; // x0
  DLWDispatchTimer *v6; // x19
  __int64 v7; // x2

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession adjustTimer](self, "adjustTimer"));
  objc_release(v3);
  if ( v3 )
  {
    flags = self->flags;
    if ( (flags & 0x4000) != 0 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession adjustTimer](self, "adjustTimer"));
      v6 = v5;
      v7 = 100000000;
    }
    else
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession adjustTimer](self, "adjustTimer"));
      v6 = v5;
      if ( (flags & 0x200) == 0 )
      {
        -[DLWDispatchTimer startAt:](v5, "startAt:", -1);
LABEL_9:
        objc_release(v6);
        return;
      }
      v7 = 2000000000;
    }
    -[DLWDispatchTimer startAfter:](v5, "startAfter:", v7);
    goto LABEL_9;
  }
}