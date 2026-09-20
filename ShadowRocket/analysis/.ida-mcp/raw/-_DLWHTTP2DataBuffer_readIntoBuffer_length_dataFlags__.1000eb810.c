// -[DLWHTTP2DataBuffer readIntoBuffer:length:dataFlags:] @ 0x1000eb810
signed __int64 __cdecl -[DLWHTTP2DataBuffer readIntoBuffer:length:dataFlags:](
        DLWHTTP2DataBuffer *self,
        SEL a2,
        char *a3,
        unsigned __int64 a4,
        unsigned int *a5)
{
  unsigned __int64 v9; // x21
  void *v10; // x24
  char *v11; // x0
  size_t v12; // x25
  unsigned __int64 v13; // x26
  unsigned __int64 v14; // x8

  if ( self->_hasTotalBytes && self->_bytesSent >= self->_totalBytes )
  {
LABEL_19:
    v9 = 0;
LABEL_20:
    *a5 |= 1u;
    return v9;
  }
  if ( !-[NSMutableArray count](self->_chunks, "count") )
  {
    if ( self->_deferred )
      return -508;
    goto LABEL_19;
  }
  v9 = 0;
  while ( v9 < a4 )
  {
    if ( !-[NSMutableArray count](self->_chunks, "count") )
      break;
    v10 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](self->_chunks, "objectAtIndexedSubscript:", 0));
    v11 = (char *)objc_msgSend(v10, "length");
    if ( a4 - v9 >= (unsigned __int64)&v11[-self->_chunkOffset] )
      v12 = (size_t)&v11[-self->_chunkOffset];
    else
      v12 = a4 - v9;
    memcpy(&a3[v9], (char *)objc_msgSend(objc_retainAutorelease(v10), "bytes") + self->_chunkOffset, v12);
    v13 = self->_chunkOffset + v12;
    self->_chunkOffset = v13;
    if ( v13 >= (unsigned __int64)objc_msgSend(v10, "length") )
    {
      -[NSMutableArray removeObjectAtIndex:](self->_chunks, "removeObjectAtIndex:", 0);
      self->_chunkOffset = 0;
    }
    v9 += v12;
    objc_release(v10);
  }
  v14 = self->_bytesSent + v9;
  self->_bytesSent = v14;
  if ( self->_hasTotalBytes && v14 >= self->_totalBytes
    || !-[NSMutableArray count](self->_chunks, "count") && !self->_deferred )
  {
    goto LABEL_20;
  }
  return v9;
}
