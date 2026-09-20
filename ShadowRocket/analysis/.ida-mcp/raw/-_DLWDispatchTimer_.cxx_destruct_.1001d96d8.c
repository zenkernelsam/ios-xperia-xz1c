// -[DLWDispatchTimer .cxx_destruct] @ 0x1001d96d8
void __cdecl -[DLWDispatchTimer .cxx_destruct](DLWDispatchTimer *self, SEL a2)
{
  objc_storeStrong(&self->_eventHandler, 0);
  objc_storeStrong((id *)&self->_timer, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}
