// -[DLWKcpSession .cxx_construct] @ 0x1001710e0 size=0x48
id __cdecl -[DLWKcpSession .cxx_construct](DLWKcpSession *self, SEL a2)
{
  self->fec.rx.__end_ = 0;
  self->fec.rx.var0.__cap_ = 0;
  self->fec.rx.__begin_ = 0;
  self->fec.next = 0;
  *(_OWORD *)&self->fec.enc.m.data.__begin_ = 0u;
  *(_OWORD *)&self->fec.enc.m.data.var0.__cap_ = 0u;
  *(_OWORD *)&self->fec.enc.tree.m_root.m_matrix.data.__begin_ = 0u;
  *(_OWORD *)&self->fec.enc.tree.m_root.m_matrix.data.var0.__cap_ = 0u;
  *(_OWORD *)&self->fec.enc.tree.m_root.m_children.__begin_ = 0u;
  *(_OWORD *)&self->fec.enc.tree.m_root.m_children.var0.__cap_ = 0u;
  *(_OWORD *)&self->fec.enc.parity.__end_ = 0u;
  self->fec.lastCheck = 0;
  self->shards.__end_ = 0;
  self->shards.var0.__cap_ = 0;
  self->shards.__begin_ = 0;
  return self;
}