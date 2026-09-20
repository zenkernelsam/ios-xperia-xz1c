// -[DLWServerManager .cxx_destruct] @ 0x100072240
void __cdecl -[DLWServerManager .cxx_destruct](DLWServerManager *self, SEL a2)
{
  objc_storeStrong(&self->_serverOrGroup, 0);
  objc_storeStrong((id *)&self->_serversTable, 0);
  objc_storeStrong((id *)&self->_indexManager, 0);
  objc_storeStrong((id *)&self->_sentinel, 0);
  objc_storeStrong((id *)&self->_metaPath, 0);
  objc_storeStrong((id *)&self->_statePath, 0);
  objc_storeStrong((id *)&self->_resourcePath, 0);
  objc_storeStrong((id *)&self->_servers, 0);
  objc_storeStrong((id *)&self->_source, 0);
  objc_storeStrong((id *)&self->_deletedServerIds, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong(&self->_block, 0);
}
