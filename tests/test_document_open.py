import pytest
from conftest import error_code

@pytest.mark.parametrize('kind,ext,readonly', [('drawing','.cdw',True),('fragment','.frw',False)])
def test_open(call, doc, kind, ext, readonly):
    doc.update(kind=kind, read_only=readonly, path='/tmp/example'+ext)
    if kind=='fragment': doc['sheet']=None
    reply, calls = call('document_open', {'path':doc['path'],'read_only':readonly}, doc, 'open_document')
    assert reply['structuredContent']==doc
    assert calls[-1]['arguments']['read_only'] is readonly

@pytest.mark.parametrize('path', ['relative.cdw','/tmp/a.dxf'])
def test_bad_path(call,path):
    reply,calls=call('document_open',{'path':path})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

def test_missing_file(call):
    reply,_=call('document_open',{'path':'/tmp/missing.cdw'},setup={'errors':{'open_document':{'code':'FILE_NOT_FOUND'}}})
    assert error_code(reply)=='FILE_NOT_FOUND'
