// -[FMDatabasePool executeLocked:] @ 0x10023cac8
void __cdecl -[FMDatabasePool executeLocked:](FMDatabasePool *self, SEL a2, id a3)
{
  dispatch_sync((dispatch_queue_t)self->_lockQueue, a3);
}
