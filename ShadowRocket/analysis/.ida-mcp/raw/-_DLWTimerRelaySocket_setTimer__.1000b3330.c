// -[DLWTimerRelaySocket setTimer:] @ 0x1000b3330
void __cdecl -[DLWTimerRelaySocket setTimer:](DLWTimerRelaySocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_timer, a3);
}
