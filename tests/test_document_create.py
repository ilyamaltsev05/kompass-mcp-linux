import pytest
from conftest import error_code

@pytest.mark.parametrize('kind', ['drawing','fragment'])
def test_create(call, doc, kind):
    doc['kind'] = kind
    if kind == 'fragment': doc['sheet'] = None
    reply, calls = call('document_create', {'kind':kind}, doc, 'create_document')
    assert reply['structuredContent']['view']['layer_id'] == 'layer-1'
    assert calls[-1]['arguments'] == {'kind':kind}

def test_invalid_kind(call):
    reply, calls = call('document_create', {'kind':'part'})
    assert error_code(reply) == 'INVALID_ARGUMENT'
    assert not calls

def test_create_failure(call):
    reply, _ = call('document_create', {'kind':'drawing'}, setup={'errors':{'create_document':{'code':'CREATE_FAILED'}}})
    assert error_code(reply) == 'CREATE_FAILED'

def test_unavailable(call):
    reply, calls = call('document_create', {'kind':'drawing'}, setup={'results':{'status':{'connected':False,'reason':'Нет КОМПАС'}}})
    assert error_code(reply) == 'KOMPAS_UNAVAILABLE'
    assert not any(c['method']=='create_document' for c in calls)
