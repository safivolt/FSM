#include <stdio.h>

#include <fsm.h>
#include <../dispatcher/event_dispatcher.h>

FStateMachine::FStateMachine(uint8_t maxStates, uint8_t initialState, const char* name, state_parser_cb state_parser ) :
        MAX_STATES(maxStates),
        m_initialState(initialState),
        m_currentState(initialState),
        m_newState(initialState),
        m_FSMName(name),
        state_parser(state_parser)

{


}

fsm_error_t FStateMachine::init()
{
#ifdef __ZEPHYR__
    k_mutex_init(&m_eventQueueMutex);
#endif
    FSM_TRANS(m_initialState);
    m_initialized = false;
    return FSM_OK;
}

fsm_error_t FStateMachine::run()
{
    const StateMapRow* pStateMap = GetStateMap();
    assert(pStateMap != nullptr);
    StateEngine(pStateMap);
    return FSM_OK;
}


fsm_error_t FStateMachine::FSM_TRANS(uint8_t new_State)
{
    m_newState = new_State;
    return FSM_OK;
}

// std::chrono::time_point<std::chrono::steady_clock> FStateMachine::GetStateElapsedTime()
// {
//     return std::chrono::steady_clock::now() ;
// }

void FStateMachine::post_event(FSMEventPtr ev)
{
#ifdef __ZEPHYR__
    if (k_mutex_lock(&m_eventQueueMutex, K_MSEC(100)) == 0) {
#else
    std::lock_guard<std::mutex> lock(m_eventQueueMutex);
#endif

    m_eventQueue.push(ev);

#ifdef __ZEPHYR__
        k_mutex_unlock(&m_eventQueueMutex);
    }
#endif

}

FSMEventPtr FStateMachine::pop_event(void)
{   
    FSMEventPtr ev;
#ifdef __ZEPHYR__
    if (k_mutex_lock(&m_eventQueueMutex, K_MSEC(100)) == 0) {
#else
    std::lock_guard<std::mutex> lock(m_eventQueueMutex);
#endif

    /* No early return here: the mutex must be released when the queue is empty too */
    if (!m_eventQueue.empty()) {
        ev = std::move(m_eventQueue.front());
        m_eventQueue.pop();
    }

#ifdef __ZEPHYR__
        k_mutex_unlock(&m_eventQueueMutex);
    }
#endif

    return ev;
}

void FStateMachine::subscribe_signal(unsigned int signal)
{
    FSMEventDispatcher::get_instance()->subscribe(signal, this);
}

void FStateMachine::unsubscribe_signal(unsigned int signal)
{
    FSMEventDispatcher::get_instance()->unsubscribe(signal, this);
}


//----------------------------------------------------------------------------
// StateEngine
//----------------------------------------------------------------------------
void FStateMachine::StateEngine(const StateMapRow* const pStateMap)
{

    // Get the pointer from the state map
    const FStateBase* state = pStateMap[m_currentState].State;
    assert(state != NULL);


    //check if theres a transition
    if (m_newState != m_currentState) {
        
        if(state_parser == nullptr){
            printf("[%s] - [TRANS] %u -> %u \n",m_FSMName, m_currentState, m_newState);
        }else{
            printf("[%s] - [TRANS] %s -> %s \n",m_FSMName, state_parser(m_currentState), state_parser(m_newState));
        }
        

        // Error check that the new state is valid before proceeding
        assert(m_newState < MAX_STATES);


        FSMEvent exit_event(FSM_EXIT_SIGNAL);

        state->InvokeStateAction(this, &exit_event);

        // Switch to the new current state
        SetCurrentState(m_newState);
        state = pStateMap[m_currentState].State;

        m_initialized =  false;
    }


    if (!m_initialized) {
        FSMEvent entry_event(FSM_ENTRY_SIGNAL);
        state->InvokeStateAction(this, &entry_event);
        // m_stateTimer =  std::chrono::steady_clock::now();
        m_initialized =  true;
    }

    FSMEventPtr ev;

    while ((ev = pop_event()) != nullptr) {

        state->InvokeStateAction(this, ev.get());

#ifdef __ZEPHYR__
        /* shared_ptr reference counts are not atomic in the Zephyr toolchain, and other
         * state machines on other threads may hold this event: drop it with the scheduler locked */
        k_sched_lock();
        ev.reset();
        k_sched_unlock();
#endif
    }

    FSMEvent exec_event(FSM_RUN_SIGNAL);
    state->InvokeStateAction(this, &exec_event);

}