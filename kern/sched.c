#include <env.h>
#include <pmap.h>
#include <printk.h>

/* Overview:
 *   Implement a round-robin scheduling to select a runnable env and schedule it using 'env_run'.
 *
 * Post-Condition:
 *   If 'yield' is set (non-zero), 'curenv' should not be scheduled again unless it is the only
 *   runnable env.
 *
 * Hints:
 *   1. The variable 'count' used for counting slices should be defined as 'static'.
 *   2. Use variable 'env_sched_list', which contains and only contains all runnable envs.
 *   3. You shouldn't use any 'return' statement because this function is 'noreturn'.
 */
// void schedule(int yield) {
//	static int count = 0; // remaining time slices of current env
//	struct Env *e = curenv;

	/* We always decrease the 'count' by 1.
	 *
	 * If 'yield' is set, or 'count' has been decreased to 0, or 'e' (previous 'curenv') is
	 * 'NULL', or 'e' is not runnable, then we pick up a new env from 'env_sched_list' (list of
	 * all runnable envs), set 'count' to its priority, and schedule it with 'env_run'. **Panic
	 * if that list is empty**.
	 *
	 * (Note that if 'e' is still a runnable env, we should move it to the tail of
	 * 'env_sched_list' before picking up another env from its head, or we will schedule the
	 * head env repeatedly.)
	 *
	 * Otherwise, we simply schedule 'e' again.
	 *
	 * You may want to use macros below:
	 *   'TAILQ_FIRST', 'TAILQ_REMOVE', 'TAILQ_INSERT_TAIL'
	 */
	/* Exercise 3.12: Your code here. */
//	if(yield || count == 0 || e == NULL || e->env_status != ENV_RUNNABLE){
//		if(e!=NULL && e->env_status == ENV_RUNNABLE){
//			TAILQ_REMOVE(&env_sched_list, e, env_sched_link);
//			TAILQ_INSERT_TAIL(&env_sched_list, e, env_sched_link);
//		}
//		e = TAILQ_FIRST(&env_sched_list);
//		if(e==NULL){
//			panic("schedule: no runnable envs\n");
//		}
//		count = e->env_pri;
//	}
//	count--;
//	env_run(e);
//}

void schedule(int yield) {
	static int clock = -1; // 当前时间片，从 0 开始计数
	clock++;

	/* (1) 遍历 env_edf_sched_list，如果进程进入了新的运行周期（可通过 clock == env_period_deadline 判断），则更新 env_period_deadline，并将 env_runtime_left 设置为 env_edf_runtime。 */
	/* 在此实现你的代码 */
	struct Env *env;
	LIST_FOREACH(env, &env_edf_sched_list, env_edf_sched_link){
		if(clock == env->env_period_deadline){
			env->env_period_deadline += env->env_edf_period;
			env->env_runtime_left = env->env_edf_runtime;
		}
	}

	/* (2) 遍历 env_edf_sched_list，选取 env_runtime_left 大于 0 且 env_period_deadline 最小的进程调度（若相同，则选择 env_id 最小的进程）。如果不存在这样的进程，则不进行调度。 */
	/* 在此实现你的代码 */
	struct Env *e1=NULL;
	int min = 2147483600;
	int envid=2147483600;
	LIST_FOREACH(env, &env_edf_sched_list, env_edf_sched_link){
		if(env->env_runtime_left<=0)continue;
		if(env->env_period_deadline < min){
			min=env->env_period_deadline;
			e1=env;
			envid=env->env_id;
		}
		else if(env->env_period_deadline == min && env->env_id<envid){
			e1=env;
			envid=env->env_id;
		}
	}
	if(e1!=NULL){
		e1->env_runtime_left--;
		env_run(e1);
	}

	/* (3) 使用课下实现的 RR 算法调度 env_sched_list 中的进程。 */
	static int count = 0; // remaining time slices of current env
	static struct Env *RR_env=NULL;
	struct Env *e = RR_env; // 请根据提示修改这行代码

	/* 请将 Exercise 3.12 中的代码粘贴至此 */
	if(yield || count == 0 || e == NULL || e->env_status != ENV_RUNNABLE){
		if(e!=NULL && e->env_status == ENV_RUNNABLE){
			TAILQ_REMOVE(&env_sched_list, e, env_sched_link);
			TAILQ_INSERT_TAIL(&env_sched_list, e, env_sched_link);
		}
		e = TAILQ_FIRST(&env_sched_list);
		if(e==NULL){
			panic("schedule: no runnable envs\n");
		}
		count = e->env_pri;
	}
	count--;
	RR_env=e;
	env_run(e);
}
