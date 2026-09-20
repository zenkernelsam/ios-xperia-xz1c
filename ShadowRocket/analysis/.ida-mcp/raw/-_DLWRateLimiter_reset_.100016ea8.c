// -[DLWRateLimiter reset] @ 0x100016ea8
void __cdecl -[DLWRateLimiter reset](DLWRateLimiter *self, SEL a2)
{
  self->_tokens = 0.0;
  self->_lastTime = sub_100016DE0();
}
