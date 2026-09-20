// -[DLWScriptItem .cxx_destruct] @ 0x10000a76c
void __cdecl -[DLWScriptItem .cxx_destruct](DLWScriptItem *self, SEL a2)
{
  objc_destroyWeak((id *)&self->_message);
  objc_storeStrong((id *)&self->_regex, 0);
  objc_storeStrong((id *)&self->_updater, 0);
  objc_storeStrong((id *)&self->_crontab, 0);
  objc_storeStrong((id *)&self->_kv, 0);
  objc_storeStrong((id *)&self->_lock, 0);
  objc_storeStrong((id *)&self->_code, 0);
  objc_storeStrong((id *)&self->_jsvar, 0);
  objc_storeStrong((id *)&self->_uuid, 0);
  objc_storeStrong((id *)&self->_fileURL, 0);
  objc_storeStrong((id *)&self->_dict, 0);
}
