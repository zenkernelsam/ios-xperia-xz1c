// -[DLWMasqueSocket cancelTickTimer] @ 0x100031af4
void __cdecl -[DLWMasqueSocket cancelTickTimer](DLWMasqueSocket *self, SEL a2)
{
  DLWDispatchTimer *tickTimer; // x0
  DLWDispatchTimer *v4; // x0

  tickTimer = self->_tickTimer;
  if ( tickTimer )
  {
    -[DLWDispatchTimer stop](tickTimer, "stop");
    v4 = self->_tickTimer;
    self->_tickTimer = 0;
    objc_release(v4);
  }
}
