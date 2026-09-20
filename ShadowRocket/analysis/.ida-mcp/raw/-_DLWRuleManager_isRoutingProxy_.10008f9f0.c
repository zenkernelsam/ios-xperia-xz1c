// -[DLWRuleManager isRoutingProxy] @ 0x10008f9f0
bool __cdecl -[DLWRuleManager isRoutingProxy](DLWRuleManager *self, SEL a2)
{
  return (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)1;
}
