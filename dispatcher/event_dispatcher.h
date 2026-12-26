#ifndef EVENT_DISPATCHER_H
#define EVENT_DISPATCHER_H

#include <unordered_map>
#include <vector>
#include <algorithm>

#ifdef __ZEPHYR__
#include <zephyr/kernel.h>
#else
#include <mutex>
#endif

#include <../state_machine/fsm.h>

class FSMEventDispatcher {

    private:
        /* map of signal to list of subscribers */
        std::unordered_map<unsigned int, std::vector<FStateMachine*>> m_subscribers;

#ifdef __ZEPHYR__
        struct k_mutex m_mutex;

        /* Initializes the mutex */
        FSMEventDispatcher();
#else
        /* mutex for protecting the subscribers map */
        std::mutex m_mutex;
#endif

    public:
        /**
         * @brief Default Instance method to get singleton instance
         * 
         * @return FSMEventDispatcher* default instance of the event dispatcher
         */
        static FSMEventDispatcher* get_instance();

        /**
         * @brief Subscribe a FSM to a signal
         * 
         * @param signal signal to subscribe to
         * @param fsm FSM to subscribe
         */
        void subscribe(unsigned int signal, FStateMachine* fsm);

        /**
         * @brief Unsubscribe a FSM from a signal
         * 
         * @param signal signal to unsubscribe from
         * @param fsm FSM to unsubscribe
         */
        void unsubscribe(unsigned int signal, FStateMachine* fsm);

        /**
         * @brief Dispatch an event to all subscribed FSMs
         * 
         * @param ev event to dispatch
         */
        void dispatch(FSMEventPtr ev);

};



#endif // EVENT_DISPATCHER_H