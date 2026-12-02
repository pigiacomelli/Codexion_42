/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_internal.h                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pgiacome <pgiacome@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 10:00:00 by pgiacome          #+#    #+#             */
/*   Updated: 2026/12/02 10:12:05 by pgiacome         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODER_INTERNAL_H
# define CODER_INTERNAL_H

# include "codexion.h"

int		coder_finished(t_coder *coder);
int		coder_run_cycle(t_coder *coder);
void	coder_run_single(t_coder *coder);

#endif
