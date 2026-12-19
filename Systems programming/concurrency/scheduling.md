scheduling policy:
    Fifo:
        - tasks are executed in the order they arrive, with no preemption.
        - cons: high latency for long-running tasks, as they can block shorter tasks from executing.
    round robin:
        - alternate between tasks in a circular order, giving each task an equal share of CPU time.
        - pre-emptive multitasking: allows the operating system to interrupt a running task to switch to another task, ensuring that all tasks get a chance to execute.
        - in contrast to cooperative multitasking, where tasks voluntarily yield control, round robin scheduling ensures that no single task can monopolize the CPU.
        - pros: fair distribution of CPU time, prevents starvation of tasks, reduces latency for shorter tasks.
        - cons: we would like to prioritize tasks based on their priority, which round robin does not inherently do.
    Priority queue:
        - how priority number is calculated:
            - it is based on the task's importance, urgency, or other criteria defined by the system or application.
            - nice value: a lower nice value indicates a higher priority, while a higher nice value indicates a lower priority.

        - tasks are assigned a priority level, and the scheduler selects the highest-priority task to execute next.
        - pre-emptive multitasking: allows the operating system to interrupt a running task if a higher-priority task becomes ready to run.
        - pros: allows for prioritization of critical tasks, can improve responsiveness for high-priority tasks.
        - cons: lower-priority tasks may experience starvation if higher-priority tasks continuously arrive, leading to potential delays in their execution.

    MLFQ (Multi-Level Feedback Queue):
        - tasks are assigned to different queues based on their priority and behavior, with each queue having its own scheduling policy.
        - tasks can move between queues based on their execution history, allowing for dynamic adjustment of priorities.
        - if a task uses more of the time slice than expected(compute-intensive), it may be moved to a lower-priority queue, while tasks that yield or complete quickly may be promoted to higher-priority queues.
        - if a task(more interactive) is waiting for I/O or other events, it may be moved to a higher-priority queue to ensure responsiveness.
        - how priority number is calculated here:
            - queue priority: each queue has a priority level, with higher-priority queues being serviced before lower-priority queues.
        - pre-emptive multitasking: allows the operating system to interrupt a running task if a higher-priority task becomes ready to run.
        - pros: provides a balance between responsiveness and fairness, allows for dynamic adjustment of priorities based on task behavior.
        - cons: more complex to implement and manage, may require tuning of parameters to achieve optimal performance.
