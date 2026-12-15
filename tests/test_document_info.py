import pytest
from conftest import error_code

@pytest.mark.parametrize('kind,modified', [('drawing',False),('drawing',True),('fragment',False)])
def test_info(call, doc, kind, modified):
    doc.update(kind=kind, modified=modified)
    if kind == 'fragment': doc['sheet']=None
    reply, _ = call('document_info', {'document_id':'doc-1'})
    assert reply['structuredContent'] == doc

def test_missing(call):
    reply, _ = call('document_info', {'document_id':'missing'})
    assert error_code(reply) == 'DOCUMENT_NOT_FOUND'

def test_unavailable(call):
    reply, _ = call('document_info', {'document_id':'doc-1'}, setup={'results':{'status':{'connected':False,'reason':'Нет КОМПАС'}}})
    assert error_code(reply) == 'KOMPAS_UNAVAILABLE'
