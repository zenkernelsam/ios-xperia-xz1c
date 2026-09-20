// -[DLWXHTTP1Socket .cxx_destruct] @ 0x1000c8e8c
void __cdecl -[DLWXHTTP1Socket .cxx_destruct](DLWXHTTP1Socket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_download, 0);
  objc_storeStrong((id *)&self->_upload, 0);
  objc_storeStrong((id *)&self->_timer, 0);
  objc_storeStrong((id *)&self->_uuid, 0);
  objc_storeStrong((id *)&self->writeQueue, 0);
}
