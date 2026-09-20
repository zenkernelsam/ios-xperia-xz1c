// -[DLWTailscaleSocket scheduleTickTimerFast:immediate:] @ 0x100130f3c
void __cdecl -[DLWTailscaleSocket scheduleTickTimerFast:immediate:](DLWTailscaleSocket *self, SEL a2, bool a3, bool a4)
{
  _BOOL4 v4; // w20
  _BOOL4 v5; // w21
  DLWDispatchTimer *v7; // x22
  bool v8; // zf
  bool v9; // zf
  __int64 v10; // x21
  __int64 v11; // x22
  int64_t v12; // x1
  dispatch_time_t v13; // x20
  DLWDispatchTimer *v14; // x19

  v4 = a4;
  v5 = a3;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
  objc_release(v7);
  if ( v7 )
  {
    if ( self->_tickTimerParked
      || self->_tickWireGuardDeadlineMode
      || (self->_tickFastMode == v5 ? (v8 = !v4) : (v8 = 0), !v8) )
    {
      self->_tickFastMode = v5;
      self->_tickTimerParked = 0;
      self->_tickWireGuardDeadlineMode = 0;
      v9 = !v5;
      if ( v5 )
        v10 = 250000000;
      else
        v10 = 1000000000;
      if ( v9 )
        v11 = 250000000;
      else
        v11 = 50000000;
      if ( v4 )
        v12 = 0;
      else
        v12 = v10;
      v13 = dispatch_time(0, v12);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
      -[DLWDispatchTimer startAt:interval:leeway:](v14, "startAt:interval:leeway:", v13, v10, v11);
      objc_release(v14);
    }
  }
}
