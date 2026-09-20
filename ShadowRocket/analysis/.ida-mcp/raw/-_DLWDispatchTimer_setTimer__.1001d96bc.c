// -[DLWDispatchTimer setTimer:] @ 0x1001d96bc
void __cdecl -[DLWDispatchTimer setTimer:](DLWDispatchTimer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_timer, a3);
}
