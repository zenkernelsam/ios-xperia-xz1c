// -[DLWRuleManager isRoutingDirect] @ 0x10008fa0c
bool __cdecl -[DLWRuleManager isRoutingDirect](DLWRuleManager *self, SEL a2)
{
  return (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)2;
}
