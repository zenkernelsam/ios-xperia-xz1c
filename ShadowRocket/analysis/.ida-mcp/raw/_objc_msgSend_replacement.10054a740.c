// _objc_msgSend$replacement @ 0x10054a740
id objc_msgSend_replacement(void *a1, const char *a2, ...)
{
  return objc_msgSend(a1, "replacement");
}
