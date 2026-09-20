// -[DLWRoutingManager .cxx_destruct] @ 0x10014cd8c
void __cdecl -[DLWRoutingManager .cxx_destruct](DLWRoutingManager *self, SEL a2)
{
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong((id *)&self->_scene, 0);
  objc_storeStrong((id *)&self->_group, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_sentinel, 0);
  objc_storeStrong((id *)&self->_routing, 0);
  objc_storeStrong((id *)&self->_lastRuleFileName, 0);
  objc_storeStrong((id *)&self->_sceneManager, 0);
}
