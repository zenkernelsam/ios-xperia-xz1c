// -[DLWXHTTPMapEntry closeStreamId:] @ 0x100032eac
bool __cdecl -[DLWXHTTPMapEntry closeStreamId:](DLWXHTTPMapEntry *self, SEL a2, signed __int64 a3)
{
  unsigned __int64 uploadCount; // x8
  unsigned __int64 v4; // x8
  signed __int64 uploadId; // x8

  if ( self->_downloadId == a3 )
  {
    self->_downloadClosed = 1;
  }
  else
  {
    uploadCount = self->_uploadCount;
    if ( uploadCount )
    {
      v4 = uploadCount - 1;
      self->_uploadCount = v4;
      if ( v4 || !self->_uploadClosing )
        return self->_downloadClosed && self->_uploadClosed;
      goto LABEL_12;
    }
  }
  uploadId = self->_uploadId;
  if ( uploadId == a3 || uploadId == -1 )
LABEL_12:
    self->_uploadClosed = 1;
  return self->_downloadClosed && self->_uploadClosed;
}
