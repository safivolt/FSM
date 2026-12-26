#include <event_dispatcher.h>

#ifdef __ZEPHYR__
FSMEventDispatcher::FSMEventDispatcher()
{
    k_mutex_init(&m_mutex);
}
#endif

FSMEventDispatcher* FSMEventDispatcher::get_instance()
{
    static FSMEventDispatcher event_dispatcher;
    return &event_dispatcher;
}

void FSMEventDispatcher::subscribe(unsigned int signal, FStateMachine* fsm)
{
#ifdef __ZEPHYR__
    if (k_mutex_lock(&m_mutex, K_MSEC(100)) == 0) {
#else
    std::lock_guard<std::mutex> lock(m_mutex);
#endif

    auto& list = m_subscribers[signal];
    if (std::find(list.begin(), list.end(), fsm) == list.end())
        list.push_back(fsm);

#ifdef __ZEPHYR__
    }
    k_mutex_unlock(&m_mutex);
#endif

}

void FSMEventDispatcher::unsubscribe(unsigned int signal, FStateMachine* fsm)
{
#ifdef __ZEPHYR__
    if (k_mutex_lock(&m_mutex, K_MSEC(100)) == 0) {
#else
    std::lock_guard<std::mutex> lock(m_mutex);
#endif

    auto& list = m_subscribers[signal];
    list.erase(std::remove(list.begin(), list.end(), fsm), list.end());

#ifdef __ZEPHYR__
    }
    k_mutex_unlock(&m_mutex);
#endif
}

void FSMEventDispatcher::dispatch(FSMEventPtr ev)
{
#ifdef __ZEPHYR__
    if (k_mutex_lock(&m_mutex, K_MSEC(100)) == 0) {
#else
    std::lock_guard<std::mutex> lock(m_mutex);
#endif

#ifdef __ZEPHYR__
        /* shared_ptr reference counts are not atomic in the Zephyr toolchain: keep the
         * subscribers' threads from running while the event is copied and released */
        k_sched_lock();
#endif

    /* No early return here: the mutex must be released when there are no subscribers too */
    auto it = m_subscribers.find(ev->sig);
    if (it != m_subscribers.end()) {
        for (auto* fsm : it->second) {
            fsm->post_event(ev);  // fan-out
        }
    }

    ev.reset();

#ifdef __ZEPHYR__
        k_sched_unlock();
        k_mutex_unlock(&m_mutex);
    }
#endif
}