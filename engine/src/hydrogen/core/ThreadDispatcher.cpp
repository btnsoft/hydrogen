#include "ThreadDispatcher.h"
#include "Mutex.h"
#include "log.h"

namespace hydrogen
{
#define  LOGDN(...)  ((void)0)


    MutexPthreadLock::MutexPthreadLock(std::recursive_mutex& m, bool lock) : _mutex(m), _locked(lock)
    {
        if (_locked)
            _mutex.lock();
    }

    MutexPthreadLock::~MutexPthreadLock()
    {
        _mutex.unlock();
    }

    ThreadDispatcher::ThreadDispatcher(): _id(0), _result(0)
    {
        _events.reserve(10);
    }

    ThreadDispatcher::~ThreadDispatcher()
    {
    }

    void ThreadDispatcher::_waitMessage()
    {
        _replyLast(0);

        while (_events.empty())
            _cond.wait(_mutex);
    }

    void ThreadDispatcher::wait()
    {
        MutexPthreadLock lock(_mutex);
        _waitMessage();
    }

    void ThreadDispatcher::get(message& ev)
    {
        {
            MutexPthreadLock lock(_mutex);
            LOGDN("get");

            _waitMessage();

            _last = _events.front();
            _events.erase(_events.begin());
            ev = _last;
        }
        _runCallbacks();
    }


    void ThreadDispatcher::_runCallbacks()
    {
        if (_last.cb)
        {
            LOGDN("running callback for id=%d", _last._id);
            _last.cb(_last);
            _last.cb = 0;
        }


        if (_last.cbFunction)
        {
            LOGDN("running callback function for id=%d", _last._id);
            _last.cbFunction();
            _last.cbFunction = std::function< void() >();
        }
    }


    bool ThreadDispatcher::empty()
    {
        MutexPthreadLock lock(_mutex);

        bool v = _events.empty();
        return v;
    }

    size_t ThreadDispatcher::size()
    {
        MutexPthreadLock lock(_mutex);
        size_t v = _events.size();
        return v;
    }

    void ThreadDispatcher::clear()
    {
        MutexPthreadLock lock(_mutex);
        _events.clear();
        _last = message();
        _id = 0;
        _result = 0;
        _replyingTo = 0;

    }

    void ThreadDispatcher::_popMessage(message& res)
    {
        _last = _events.front();
        _events.erase(_events.begin());

        LOGDN("_gotMessage id=%d, msgid=%d", _last._id, _last.msgid);
        res = _last;
    }

    bool ThreadDispatcher::peek(peekMessage& ev, bool del)
    {
        if (!ev.num)
            return false;


        bool ret = false;
        {
            MutexPthreadLock lock(_mutex);
            if (ev.num == -1)
                ev.num = (int)_events.size();

            LOGDN("peeking message");

            _replyLast(0);

            if (!_events.empty() && ev.num > 0)
            {
                if (del)
                    _popMessage(ev);
                ev.num--;
                ret = true;
            }
        }

        _runCallbacks();

        return ret;
    }

    void ThreadDispatcher::_replyLast(void* val)
    {
        _replyingTo = _last._id;
        _result = val;

        while (_last.need_reply)
        {
            LOGDN("replying to id=%d", _last._id);

            _cond.notify_all();
            _cond.wait(_mutex);
        }
    }



    void ThreadDispatcher::_waitReply(int id)
    {
        do
        {
            LOGDN("ThreadMessages::waiting reply... _replyingTo=%d  myid=%d", _replyingTo, id);
            _cond.notify_one();
            _cond.wait(_mutex);
        }
        while (_replyingTo != id);

        _last.need_reply = false;
        _cond.notify_one();
    }

    void ThreadDispatcher::reply(void* val)
    {
        MutexPthreadLock lock(_mutex);
        HY_ASSERT(_last.need_reply);
        _replyLast(val);
    }


    void* ThreadDispatcher::send(int msgid, void* arg1, void* arg2)
    {
        HY_ASSERT(msgid);

        message ev;
        ev.msgid = msgid;
        ev.arg1 = arg1;
        ev.arg2 = arg2;

        MutexPthreadLock lock(_mutex);
        _pushMessageWaitReply(ev);

        return _result;
    }

    void* ThreadDispatcher::sendCallback(void* arg1, void* arg2, callback cb, void* cbData, bool highPriority)
    {
        message ev;
        ev.arg1 = arg1;
        ev.arg2 = arg2;
        ev.cb = cb;
        ev.cbData = cbData;

        MutexPthreadLock lock(_mutex);
        _pushMessageWaitReply(ev, highPriority);

        return _result;
    }

    void ThreadDispatcher::_pushMessageWaitReply(message& msg, bool highPriority)
    {
        msg._id = ++_id;
        msg.need_reply = true;
        LOGDN("_pushMessageWaitReply id=%d msgid=%d", msg._id, msg.msgid);

        if (highPriority)
            _events.insert(_events.begin(), msg);
        else
            _events.push_back(msg);

        _waitReply(msg._id);
        LOGDN("waiting reply  %d - done", msg._id);
    }

    void ThreadDispatcher::_pushMessage(message& msg)
    {
        msg._id = ++_id;
        _events.push_back(msg);
        _cond.notify_one();
    }

    void ThreadDispatcher::post(int msgid, void* arg1, void* arg2)
    {
        message ev;
        ev.msgid = msgid;
        ev.arg1 = arg1;
        ev.arg2 = arg2;

        MutexPthreadLock lock(_mutex);
        _pushMessage(ev);
    }

    void ThreadDispatcher::postCallback(int msgid, void* arg1, void* arg2, callback cb, void* cbData)
    {
        message ev;
        ev.msgid = msgid;
        ev.arg1 = arg1;
        ev.arg2 = arg2;
        ev.cb = cb;
        ev.cbData = cbData;
        MutexPthreadLock lock(_mutex);
        _pushMessage(ev);
    }

    void ThreadDispatcher::postCallback(void* arg1, void* arg2, callback cb, void* cbData)
    {
        message ev;
        ev.arg1 = arg1;
        ev.arg2 = arg2;
        ev.cb = cb;
        ev.cbData = cbData;
        MutexPthreadLock lock(_mutex);
        _pushMessage(ev);
    }

    void ThreadDispatcher::removeCallback(int msgid, callback cb, void* cbData)
    {
        MutexPthreadLock lock(_mutex);
        for (messages::iterator i = _events.begin(); i != _events.end(); ++i)
        {
            message& m = *i;
            if (m.cb == cb && m.cbData == cbData && m.msgid == msgid)
            {
                _events.erase(i);
                break;
            }
        }
    }
    void ThreadDispatcher::postCallback(const std::function<void()>& f)
    {
        message ev;
        ev.cbFunction = f;

        MutexPthreadLock lock(_mutex);

        _pushMessage(ev);
    }

    void ThreadDispatcher::sendCallback(const std::function<void()>& f)
    {
        message ev;
        ev.cbFunction = f;
        MutexPthreadLock lock(_mutex);
        _pushMessageWaitReply(ev);
    }


    std::vector<ThreadDispatcher::message>& ThreadDispatcher::lockMessages()
    {
        _mutex.lock();
        return _events;
    }
    void ThreadDispatcher::unlockMessages()
    {
        _mutex.unlock();
    }
}
